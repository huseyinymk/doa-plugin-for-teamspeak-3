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
#include "modules/protection/last_channel.h"

#include "core/action_queue.h"
#include "core/crash_guard.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QPointer>

namespace doa {

namespace {
const QString kHotkey = QStringLiteral("doa_last_channel");
uint64 currentTab() { return ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0; }
}  // namespace

QList<MenuItemSpec> LastChannelModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Return to Last Channel"), QString(), true, [this](uint64, uint64) { returnNow(currentTab()); }}};
}

QList<HotkeySpec> LastChannelModule::hotkeys() const { return {{kHotkey, I18N_NOOP("DOA Plugin: Return to Last Channel")}}; }

void LastChannelModule::onHotkey(const QString& keyword)
{
    if (keyword == kHotkey)
        returnNow(currentTab());
}

void LastChannelModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    last_.remove(sch);
    for (auto it = pending_.begin(); it != pending_.end();)
        it = it.value().first == sch ? pending_.erase(it) : std::next(it);  // no answer comes for a closed connection
}

void LastChannelModule::onClientMove(const ClientMoveEvent& ev)
{
    // Every change of my channel counts: my own moves, Follow, Anti Move, being moved by others.
    if (ev.clientId == Plugin::instance().state().me(ev.sch) && ev.oldChannel && ev.newChannel && ev.oldChannel != ev.newChannel)
        last_[ev.sch] = ev.oldChannel;
}

void LastChannelModule::returnNow(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    if (!st.connected(sch))
        return;
    const uint64 target = last_.value(sch);
    if (!target) {
        printToTab(sch, i18n("No previous channel yet."));
        return;
    }
    if (!prot::channelExists(sch, target)) {
        printToTab(sch, i18n("Your previous channel no longer exists."));
        last_.remove(sch);
        return;
    }
    moveTo(sch, target, QString());
}

void LastChannelModule::askAndReturn(uint64 sch, uint64 channel, const QString& name)
{
    ServerState& st = Plugin::instance().state();
    const QString serverUid = st.serverUid(sch);
    const QPointer<LastChannelModule> self(this);
    const auto password = askPassword(mainWindowWidget(), name);
    if (!self)
        return;
    asking_ = false;
    if (!password)
        return;
    if (!st.connected(sch) || st.serverUid(sch) != serverUid) {
        printToTab(i18n("Could not return to %1: the connection was lost while the password was asked.").arg(name));
        return;  // the channel id belongs to that server
    }
    moveTo(sch, channel, *password);
}

void LastChannelModule::moveTo(uint64 sch, uint64 channel, const QString& password)
{
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    pending_.insert(QString::fromUtf8(rc), {sch, channel});
    const unsigned e = api.move(sch, Plugin::instance().state().me(sch), channel, password, rc);
    if (e != ERROR_ok) {
        pending_.remove(QString::fromUtf8(rc));  // not sent: no answer will come
        printToTab(sch, i18n("Could not return to %1: %2").arg(prot::channelName(sch, channel), errorText(e)));
    }
}

void LastChannelModule::onServerError(const ServerErrorEvent& ev)
{
    const auto p = pending_.find(ev.returnCode);
    if (p == pending_.end())
        return;
    const auto [sch, channel] = p.value();
    pending_.erase(p);
    if (ev.error == ERROR_ok)
        return;
    const QString name = prot::channelName(sch, channel);
    if (ev.error == ERROR_channel_invalid_password) {
        // Ask for the password (again) and retry; Cancel gives up. The dialog is modal, so it opens after TeamSpeak's
        // error callback has returned, and only one is open at a time.
        if (asking_) {
            printToTab(sch, i18n("Could not return to %1: it needs a password, and the question for another channel's password is still open. "
                                 "Try again after that.")
                                .arg(name));
            return;
        }
        asking_ = true;
        const QPointer<LastChannelModule> self(this);
        QMetaObject::invokeMethod(
            runtimeParent(),
            [self, sch = sch, channel = channel, name] {
                if (!self || !self->enabled())
                    return;
                // outside the module bus: an exception must not escape into Qt's event loop
                CrashGuard::run(self, "return to the last channel", [&] { self->askAndReturn(sch, channel, name); });
            },
            Qt::QueuedConnection);
        return;
    }
    printToTab(sch, i18n("Could not return to %1: %2").arg(name, ev.message));
}

}  // namespace doa
