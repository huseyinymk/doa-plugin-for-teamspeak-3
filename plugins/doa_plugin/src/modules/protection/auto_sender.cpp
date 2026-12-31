// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026, 2027 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
//
// This file is part of DOA Plugin for TeamSpeak 3.
//
// DOA Plugin for TeamSpeak 3 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, version 3.
//
// DOA Plugin for TeamSpeak 3 is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with DOA Plugin for TeamSpeak 3.  If not, see <https://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-only
#include "modules/protection/auto_sender.h"

#include "core/action_queue.h"
#include "core/crash_guard.h"
#include "core/general_settings.h"
#include "core/hub.h"
#include "core/server_api.h"
#include "modules/protection/context.h"

namespace doa {

namespace {
constexpr int kMaxFloodRetries = 3;
}

AutoSender& AutoSender::instance()
{
    static QPointer<AutoSender> s;  // deleted with runtimeParent() at shutdown, created again on the next use
    if (!s)
        s = new AutoSender(runtimeParent());
    return *s;
}

AutoSender::AutoSender(QObject* parent) : QObject(parent)
{
    connect(&Hub::instance(), &Hub::serverError, this, &AutoSender::answer);
    connect(&Hub::instance(), &Hub::connectStatusChanged, this, [this](uint64 sch, int status) {
        if (status == STATUS_DISCONNECTED)
            forget(sch);
    });
}

void AutoSender::send(Module* owner, uint64 sch, Command cmd, Done done, bool urgent)
{
    if (!owner || !owner->enabled() || !cmd)
        return;
    Job job{owner, std::move(cmd), std::move(done), 0};
    Tab& t = tabs_[sch];
    if (urgent)
        t.queue.prepend(job);
    else
        t.queue.append(job);
    pump(sch);
}

void AutoSender::pump(uint64 sch)
{
    if (!tabs_.contains(sch) || tabs_[sch].timer)
        return;  // nothing queued, or a paced send is already scheduled
    const GeneralSettings g = Plugin::instance().ready() ? GeneralSettings::load(Plugin::instance().settings()) : GeneralSettings{};
    tabs_[sch].pacing.setBaseGapMs(g.floodProtection ? g.floodIntervalMs : 0);
    IServerApi& api = Plugin::instance().api();
    // tabs_ is looked up again after every command: a command or its result may queue more (and rehash the table)
    while (tabs_.contains(sch) && !tabs_[sch].queue.isEmpty()) {
        const qint64 now = prot::nowMs();
        Tab& t = tabs_[sch];
        t.pacing.calm(now);
        if (const qint64 wait = t.pacing.delayMs(now); wait > 0) {
            t.timer = after(static_cast<int>(wait), [this, sch] {
                if (tabs_.contains(sch))
                    tabs_[sch].timer = nullptr;
                pump(sch);
            }, this);
            return;
        }
        const Job job = t.queue.takeFirst();
        if (!job.owner || !job.owner->enabled())
            continue;
        const QByteArray rc = api.createReturnCode();
        const QString key = QString::fromUtf8(rc);
        pending_.insert(key, {sch, job});
        unsigned error = kAutoSkipped;
        if (!CrashGuard::run(job.owner, "automatic action", [&] { error = job.cmd(rc); }) || error != ERROR_ok) {
            pending_.remove(key);  // not sent: no answer will come
            if (error != kAutoSkipped && error != ERROR_ok)
                finish(job, error, errorText(error));
            continue;
        }
        if (tabs_.contains(sch))
            tabs_[sch].pacing.sent(now);
    }
}

void AutoSender::answer(const ServerErrorEvent& ev)
{
    const auto it = pending_.find(ev.returnCode);
    if (it == pending_.end())
        return;
    Pending p = it.value();
    pending_.erase(it);
    if (ev.error == ERROR_client_is_flooding && p.job.floodRetries < kMaxFloodRetries && p.job.owner && p.job.owner->enabled()) {
        // the server's anti-flood: the same command again later, and everything after it slower
        Tab& t = tabs_[p.sch];
        const qint64 now = prot::nowMs();
        t.pacing.flooded(now);
        t.pacing.sent(now);  // the new gap counts from this refusal
        ++p.job.floodRetries;
        t.queue.prepend(p.job);
        pump(p.sch);
        return;
    }
    finish(p.job, ev.error, ev.message);
}

void AutoSender::forget(uint64 sch)
{
    if (const auto it = tabs_.find(sch); it != tabs_.end()) {
        if (it->timer) {
            it->timer->stop();
            it->timer->deleteLater();
        }
        tabs_.erase(it);
    }
    for (auto it = pending_.begin(); it != pending_.end();)
        it = it->sch == sch ? pending_.erase(it) : std::next(it);  // no answer comes for a closed connection
}

void AutoSender::finish(const Job& job, unsigned error, const QString& message)
{
    if (job.done && job.owner && job.owner->enabled())
        CrashGuard::run(job.owner, "automatic action result", [&] { job.done(error, message); });
}

}  // namespace doa
