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
#include "core/action_queue.h"

#include "core/crash_guard.h"
#include "core/logger.h"
#include "logic/i18n.h"

#include <algorithm>

namespace doa {

QString errorText(unsigned error)
{
    char* msg = nullptr;
    if (ts3().getErrorMessage && ts3().getErrorMessage(error, &msg) == ERROR_ok && msg) {
        const QString s = QString::fromUtf8(msg);
        ts3().freeMemory(msg);
        return s;
    }
    return i18n("error 0x%1").arg(error, 4, 16, QLatin1Char('0'));
}

QString ActionSummary::format() const
{
    QStringList parts{i18n("%1 succeeded").arg(ok)};
    if (failed)
        parts << i18n("%1 failed").arg(failed);
    if (skipped)
        parts << i18n("%1 skipped").arg(skipped);
    if (cancelled)
        parts << i18n("%1 cancelled").arg(cancelled);
    if (excluded)
        parts << i18n("%1 excluded").arg(excluded);
    QString text = QStringLiteral("%1: %2.").arg(title, parts.join(QStringLiteral(", ")));
    for (auto it = failuresByError.cbegin(); it != failuresByError.cend(); ++it)
        text += QStringLiteral("\n  %1: %2").arg(it.key(), it.value().join(QStringLiteral(", ")));
    if (!skippedTargets.isEmpty())
        text += i18n("\n  skipped (left meanwhile): %1").arg(skippedTargets.join(QStringLiteral(", ")));
    return text;
}

QString ActionSummary::logLine() const
{
    QString text = QStringLiteral("%1: %2 succeeded, %3 failed, %4 skipped, %5 cancelled, %6 excluded")
                       .arg(title, QString::number(ok), QString::number(failed), QString::number(skipped), QString::number(cancelled), QString::number(excluded));
    for (auto it = failuresByError.cbegin(); it != failuresByError.cend(); ++it)
        text += QStringLiteral("\n  %1: %2").arg(it.key(), it.value().join(QStringLiteral(", ")));
    return text;
}

ActionQueue::ActionQueue(std::function<QByteArray()> makeReturnCode, QObject* parent) : QObject(parent), makeReturnCode_(std::move(makeReturnCode))
{
    pace_.setSingleShot(true);
    pace_.setTimerType(Qt::PreciseTimer);  // Flood Protection's gap is a minimum, not "about"
    connect(&pace_, &QTimer::timeout, this, &ActionQueue::sendNext);
}

bool ActionQueue::start(uint64 sch, const QString& title, QList<ActionStep> steps, bool paced, int intervalMs, int excluded,
                        std::function<void(const ActionSummary&)> done)
{
    if (running_)
        return false;
    steps_ = std::move(steps);
    done_ = std::move(done);
    summary_ = ActionSummary{};
    summary_.sch = sch;
    summary_.title = title;
    summary_.excluded = excluded;
    next_ = 0;
    paced_ = paced;
    intervalMs_ = intervalMs;
    cancelled_ = false;
    retriesInFlight_ = 0;
    cancelledRetries_ = 0;
    retries_.clear();
    running_ = true;
    starting_ = true;  // steps resolved inside start() do not finish the action yet
    logInfo(QStringLiteral("queue"), QStringLiteral("%1: %2 steps, %3").arg(title, QString::number(steps_.size()), paced ? QStringLiteral("paced %1 ms").arg(intervalMs) : QStringLiteral("immediate")));
    if (paced_) {
        sendNext();
    } else {
        while (running_ && next_ < steps_.size())
            sendStep(next_++, 0);
    }
    starting_ = false;
    QMetaObject::invokeMethod(this, &ActionQueue::maybeFinish, Qt::QueuedConnection);
    return true;
}

void ActionQueue::sendNext()
{
    if (!running_ || cancelled_ || next_ >= steps_.size()) {
        maybeFinish();
        return;
    }
    sendStep(next_++, 0);
    if (next_ < steps_.size())
        pace_.start(intervalMs_);
    maybeFinish();
}

void ActionQueue::sendStep(int index, int retries)
{
    const QByteArray rc = makeReturnCode_();
    Pending p;
    p.step = index;
    p.retries = retries;
    p.timeout = new QTimer(this);
    p.timeout->setSingleShot(true);
    connect(p.timeout, &QTimer::timeout, this, [this, rc] { resolve(rc, false, i18n("no response from server")); });
    pending_.insert(rc, p);
    p.timeout->start(responseTimeoutMs_);
    unsigned local = ERROR_ok;
    // sent from the pace timer or a flood retry too: an exception must not escape into Qt's event loop
    if (!CrashGuard::run(nullptr, "action step", [&] { local = steps_.at(index).send(rc); }))
        resolve(rc, false, i18n("internal error (see the DOA Plugin log)"));
    else if (local == kStepSkipped)
        resolve(rc, false, QString(), true);
    else if (local != ERROR_ok)
        resolve(rc, false, errorText(local));
}

void ActionQueue::fail(int step, const QString& error)
{
    ++summary_.failed;
    summary_.failuresByError[error] << steps_.at(step).targetLabel;
}

void ActionQueue::resolve(const QByteArray& rc, bool ok, const QString& error, bool skipped)
{
    auto it = pending_.find(rc);
    if (it == pending_.end())
        return;
    const Pending p = it.value();
    pending_.erase(it);
    p.timeout->deleteLater();
    const QString& label = steps_.at(p.step).targetLabel;
    if (skipped) {
        ++summary_.skipped;
        summary_.skippedTargets << label;
    } else if (ok) {
        ++summary_.ok;
        summary_.okTargets << label;
    } else {
        fail(p.step, error);
    }
    maybeFinish();
}

bool ActionQueue::onServerError(const ServerErrorEvent& ev)
{
    const QByteArray rc = ev.returnCode.toUtf8();
    auto it = pending_.find(rc);
    if (it == pending_.end())
        return false;
    if (ev.error == ERROR_client_is_flooding && it->retries < 5) {
        const Pending p = it.value();
        pending_.erase(it);
        p.timeout->deleteLater();
        ++retriesInFlight_;
        // Back off: stop paced sending while the server reports flooding, then continue slower.
        pace_.stop();
        if (paced_)
            intervalMs_ = std::max(intervalMs_, std::min(intervalMs_ * 2, 3000));  // slower, never faster
        // retries one after another, not all at the same instant (that would flood again)
        const int delay = floodRetryDelayMs_ + (retriesInFlight_ - 1) * kRetrySpacingMs;
        logWarning(QStringLiteral("queue"), QStringLiteral("Flood protection triggered; retrying '%1' in %2 ms").arg(steps_.at(p.step).targetLabel, QString::number(delay)));
        QTimer* retry = after(delay, [this, p] {
            for (int i = 0; i < retries_.size(); ++i)
                if (retries_.at(i).step == p.step) {
                    retries_.removeAt(i);
                    break;
                }
            --retriesInFlight_;
            if (!running_)
                return;
            if (cancelled_) {  // cancelled meanwhile: the retry is not sent
                ++cancelledRetries_;
                maybeFinish();
                return;
            }
            sendStep(p.step, p.retries + 1);
            if (paced_ && next_ < steps_.size() && !cancelled_ && !pace_.isActive())
                pace_.start(intervalMs_);
        }, this);  // owned by the queue: never fires after it is gone
        retries_.append({retry, p.step});
        return true;
    }
    resolve(rc, ev.error == ERROR_ok, ev.message.isEmpty() ? errorText(ev.error) : ev.message);
    return true;
}

void ActionQueue::cancel()
{
    if (!running_)
        return;
    cancelled_ = true;
    pace_.stop();
    maybeFinish();
}

void ActionQueue::maybeFinish()
{
    if (!running_ || starting_)
        return;
    const bool allSent = next_ >= steps_.size() || cancelled_;
    if (!allSent || !pending_.isEmpty() || retriesInFlight_ > 0)
        return;
    summary_.cancelled = (cancelled_ ? static_cast<int>(steps_.size()) - next_ : 0) + cancelledRetries_;
    running_ = false;
    logInfo(QStringLiteral("queue"), summary_.logLine());
    const auto done = std::move(done_);
    done_ = nullptr;
    const ActionSummary summary = summary_;
    if (done)
        CrashGuard::run(nullptr, "action finished", [&] { done(summary); });
    CrashGuard::run(nullptr, "action finished listener", [&] { emit finished(summary); });  // the last answer came in TeamSpeak's callback
}

}  // namespace doa

namespace doa {

void ActionQueue::onDisconnected(uint64 sch)
{
    if (!running_ || summary_.sch != sch)
        return;
    pace_.stop();
    starting_ = true;  // finish once, after everything below is counted
    for (const Retry& r : std::as_const(retries_)) {
        if (!r.timer)
            continue;
        delete r.timer.data();
        --retriesInFlight_;
        fail(r.step, i18n("disconnected"));
    }
    retries_.clear();
    const QList<QByteArray> unanswered = pending_.keys();
    for (const QByteArray& rc : unanswered)
        resolve(rc, false, i18n("disconnected"));
    if (!cancelled_)
        for (; next_ < steps_.size(); ++next_)
            fail(next_, i18n("disconnected"));
    starting_ = false;
    logWarning(QStringLiteral("queue"), QStringLiteral("%1: the connection was lost").arg(summary_.title));
    maybeFinish();
}

void ActionQueue::abort()
{
    pace_.stop();
    for (const Retry& r : std::as_const(retries_))
        delete r.timer.data();  // never fires into a later action
    retries_.clear();
    for (auto it = pending_.begin(); it != pending_.end(); ++it)
        delete it->timeout;
    pending_.clear();
    running_ = false;
    cancelled_ = true;
    retriesInFlight_ = 0;
    done_ = nullptr;
}

}  // namespace doa
