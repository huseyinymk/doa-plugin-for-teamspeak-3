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
#include "modules/tools/ban_manager.h"

#include "core/server_state.h"
#include "logic/friends/friend_list.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/ban_manager_window.h"

namespace doa {

namespace {
QString clientText(uint64 sch, anyID client, size_t flag)
{
    char* p = nullptr;
    if (ts3().getClientVariableAsString(sch, client, flag, &p) != ERROR_ok || !p)
        return QString();
    const QString s = QString::fromUtf8(p);
    ts3().freeMemory(p);
    return s;
}
}  // namespace

void BanManagerModule::init()
{
    // plugin enabled while connected: the clients already there
    after(3000, [this] {
        uint64* handlers = nullptr;
        if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
            return;
        for (uint64* p = handlers; *p; ++p)
            if (Plugin::instance().state().connected(*p) && !prot::isForeignTab(*p))
                rememberAll(*p);
        ts3().freeMemory(handlers);
    }, this);
}

QList<MenuItemSpec> BanManagerModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Ban List Manager…"), I18N_NOOP("Tools"), false,
             [](uint64 sch, uint64) { BanManagerWindow::open(sch); }}};
}

void BanManagerModule::rememberAll(uint64 sch)
{
    rememberMe(sch);
    const anyID me = Plugin::instance().state().me(sch);
    anyID* ids = nullptr;
    if (ts3().getClientList(sch, &ids) != ERROR_ok || !ids)
        return;
    for (anyID* p = ids; *p; ++p)
        if (*p != me)
            remember(sch, *p);
    ts3().freeMemory(ids);
}

void BanManagerModule::rememberMe(uint64 sch)
{
    const ServerState& st = Plugin::instance().state();
    const QString uid = st.uid(sch, st.me(sch));
    if (!uid.isEmpty())
        mine_[st.serverUid(sch)].insert(uid);
}

void BanManagerModule::remember(uint64 sch, anyID client)
{
    // only what "Ban from History" shows (a full client read on every channel switch cost about ten SDK calls)
    const QString uid = clientText(sch, client, CLIENT_UNIQUE_IDENTIFIER);
    int type = 0;
    ts3().getClientVariableAsInt(sch, client, CLIENT_TYPE, &type);
    if (uid.isEmpty() || type == 1)  // query clients are not banned from here
        return;
    RecentClient& r = seen_[{sch, client}];
    r = RecentClient{};  // a reused client ID must not keep anything of the one before
    r.uid = uid;
    r.nickname = clientText(sch, client, CLIENT_NICKNAME);
    uint64 dbId = 0;
    ts3().getClientVariableAsUInt64(sch, client, CLIENT_DATABASE_ID, &dbId);
    r.dbId = dbId;
    rememberIp(sch, client);
}

void BanManagerModule::rememberIp(uint64 sch, anyID client)
{
    const auto it = seen_.find({sch, client});
    if (it == seen_.end())
        return;
    char* ip = nullptr;
    if (ts3().getConnectionVariableAsString(sch, client, CONNECTION_CLIENT_IP, &ip) == ERROR_ok && ip) {
        if (*ip)
            it->ip = QString::fromUtf8(ip);
        ts3().freeMemory(ip);
    }
}

void BanManagerModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        for (auto it = seen_.begin(); it != seen_.end();)
            it = it.key().first == sch ? seen_.erase(it) : std::next(it);
        return;
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch))
        return;
    rememberMe(sch);
    // the clients already there (the channel list arrives right after "established")
    after(3000, [this, sch] {
        if (Plugin::instance().state().connected(sch))
            rememberAll(sch);
    }, this);
}

void BanManagerModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    ServerState& st = Plugin::instance().state();
    if (ev.clientId == st.me(ev.sch))
        return;
    const QPair<uint64, anyID> key{ev.sch, ev.clientId};
    switch (sightingOf(ev.oldChannel, ev.newChannel, ev.visibility, ev.kind == ClientMoveEvent::Subscription)) {
    case Sighting::OutOfView:  // TeamSpeak forgets them and their ID may soon be someone else's
        seen_.remove(key);
        return;
    case Sighting::Joined:
    case Sighting::CameInView:
        remember(ev.sch, ev.clientId);
        return;
    case Sighting::None:
        if (!seen_.contains(key))
            remember(ev.sch, ev.clientId);
        return;
    case Sighting::Left:
        break;
    }
    // Left the server (disconnect, timeout, kick or ban): remember them for "Ban from History".
    if (!seen_.contains(key))
        remember(ev.sch, ev.clientId);  // in case TeamSpeak still knows them
    const auto it = seen_.find(key);
    if (it == seen_.end())
        return;
    RecentClient r = it.value();
    seen_.erase(it);
    const QString server = st.serverUid(ev.sch);
    if (mine_.value(server).contains(r.uid))
        return;  // another tab of mine
    r.leftAt = QDateTime::currentDateTime();
    RecentClients::instance().add(server, r);
}

void BanManagerModule::onClientUpdated(uint64 sch, anyID client)
{
    const auto it = seen_.find({sch, client});
    if (it == seen_.end())
        return;
    const QString nick = clientText(sch, client, CLIENT_NICKNAME);  // a new nickname is what the history shows
    if (!nick.isEmpty())
        it->nickname = nick;
}

void BanManagerModule::onConnectionInfo(uint64 sch, anyID client) { rememberIp(sch, client); }

}  // namespace doa
