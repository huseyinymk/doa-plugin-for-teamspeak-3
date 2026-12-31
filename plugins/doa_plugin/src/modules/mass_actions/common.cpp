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
#include "modules/mass_actions/common.h"

#include "core/crash_guard.h"
#include "core/general_settings.h"
#include "core/hub.h"
#include "core/module.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/i18n.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QAbstractButton>
#include <QTabBar>
#include <QTabWidget>

namespace doa::mass {

namespace {
QPointer<Module> g_module;
}

void setMassModule(Module* m) { g_module = m; }

bool guarded(const char* what, const std::function<void()>& fn)
{
    if (g_module && !g_module->enabled())
        return false;  // disabled after an earlier error: its leftover callbacks do nothing
    return CrashGuard::run(g_module, what, fn);
}

Reservation::Reservation(uint64 sch, const QString& title)
{
    ++count_;
    connect(&Hub::instance(), &Hub::cancelRequested, this, [this, sch, title] {
        if (!held_)
            return;
        cancelled_ = true;
        release();
        if (!title.isEmpty())
            printToTab(sch, i18n("%1 was cancelled before it started; nothing was done.").arg(title));
    });
}

void Reservation::release()
{
    if (!held_)
        return;
    held_ = false;
    --count_;
}

bool refuseWhileBusy(uint64 sch)
{
    if (!massActionBusy())
        return false;
    printToTab(sch, i18n("Another action is still running. Use Mass Actions > Cancel Running Action first."));
    return true;
}

bool runSteps(uint64 sch, const QString& title, QList<ActionStep> steps, int excluded, std::function<void(const ActionSummary&)> done)
{
    ActionQueue& q = Plugin::instance().queue();
    if (refuseWhileBusy(sch))
        return false;
    const GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
    std::function<void(const ActionSummary&)> safeDone;
    if (done)
        safeDone = [done = std::move(done)](const ActionSummary& s) { guarded("mass action result", [&] { done(s); }); };
    return q.start(sch, title, std::move(steps), g.floodProtection, g.floodIntervalMs, excluded, std::move(safeDone));
}

bool runForTargets(uint64 sch, const QString& title, const PickerResult& r, const std::function<unsigned(anyID, const QByteArray&)>& send,
                   std::function<void(const ActionSummary&)> done)
{
    QList<ActionStep> steps;
    for (anyID id : r.targets) {
        const QString uid = r.uids.value(id);
        steps.append({targetName(sch, r, id), [send, sch, id, uid](const QByteArray& rc) {
                          return stillSameClient(sch, id, uid) ? send(id, rc) : kStepSkipped;
                      }});
    }
    return runSteps(sch, title, std::move(steps), r.excluded, std::move(done));
}

void pick(uint64 sch, PickerOptions o, std::function<void(const PickerResult&)> onAccept)
{
    TargetPicker::open(&pluginPickerSource(), sch, std::move(o),
                       [onAccept = std::move(onAccept)](const PickerResult& r) { guarded("mass action", [&] { onAccept(r); }); });
}

bool stillSameClient(uint64 sch, anyID id, const QString& uidAtRun)
{
    if (uidAtRun.isEmpty())
        return true;  // no UID known (should not happen): let the server decide
    return Plugin::instance().state().uid(sch, id) == uidAtRun;
}

bool stillInChannel(uint64 sch, anyID id, const QString& uidAtRun, uint64 channel)
{
    return stillSameClient(sch, id, uidAtRun) && Plugin::instance().state().channelOf(sch, id) == channel;
}

bool onServer(uint64 sch, const QString& serverUid)
{
    const ServerState& st = Plugin::instance().state();
    return st.connected(sch) && st.serverUid(sch) == serverUid;
}

std::optional<QString> passwordForMove(uint64 sch, uint64 channel, const QString& title)
{
    const ChannelInfo ch = Plugin::instance().state().channel(sch, channel);
    if (!ch.password)
        return QString();
    const QString serverUid = Plugin::instance().state().serverUid(sch);
    const std::optional<QString> password = askPassword(nullptr, ch.name);
    if (password && !onServer(sch, serverUid)) {
        printToTab(i18n("%1: the connection changed while the password was asked; nobody was moved.").arg(title));
        return std::nullopt;
    }
    return password;
}

QString nick(uint64 sch, anyID id)
{
    const QString n = Plugin::instance().state().nickname(sch, id);
    return n.isEmpty() ? i18n("client %1").arg(id) : n;
}

QString targetName(uint64 sch, const PickerResult& r, anyID id)
{
    const QString n = r.names.value(id);
    return n.isEmpty() ? nick(sch, id) : n;
}

uint64 currentSch() { return ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0; }

QPointer<QTabWidget> chatTabsOf(uint64 sch)
{
    // Only the shown server tab's chat widget is visible: for another tab it cannot be told apart.
    if (sch != currentSch())
        return nullptr;
    QWidget* mw = mainWindowWidget();
    if (!mw)
        return nullptr;
    for (QTabWidget* tw : mw->findChildren<QTabWidget*>(QStringLiteral("ChatTabWidget")))
        if (tw->isVisible())
            return tw;
    return nullptr;
}

int closeNewChatTabs(QTabWidget* tw, int fromIndex, const QStringList& nicknames)
{
    if (!tw)
        return -1;
    // TeamSpeak closes private chat tabs through the tab's own close button ("ChatTabCloseButton");
    // the tabCloseRequested signals are not connected, so click that button.
    QTabBar* bar = tw->findChild<QTabBar*>();
    if (!bar)
        return -1;
    // A tab may show "&" escaped ("&&"), as it is, or as a mnemonic Qt added: names are compared without it.
    const auto plain = [](QString name) { return name.remove(QLatin1Char('&')); };
    QStringList names;
    for (const QString& n : nicknames)
        names << plain(n);
    int closed = 0;
    for (int i = tw->count() - 1; i >= std::max(0, fromIndex); --i) {
        if (!names.contains(plain(tw->tabText(i))))
            continue;
        QWidget* btn = bar->tabButton(i, QTabBar::RightSide);
        if (!btn)
            btn = bar->tabButton(i, QTabBar::LeftSide);
        if (auto* b = qobject_cast<QAbstractButton*>(btn)) {
            b->click();
            ++closed;
        }
    }
    return closed;
}

}  // namespace doa::mass
