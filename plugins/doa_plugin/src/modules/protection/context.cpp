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
#include "modules/protection/context.h"

#include "core/server_api.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "core/trusted_list.h"
#include "logic/i18n.h"
#include "logic/mono_clock.h"
#include "logic/protection/placeholders.h"
#include "logic/protection/rate_limiter.h"
#include "logic/text_cut.h"
#include "modules/protection/auto_sender.h"

#include <QDateTime>

namespace doa::prot {

qint64 nowMs() { return monoMs(); }  // monotonic: rate limits and windows ignore changes of the PC clock

QString channelName(uint64 sch, uint64 cid) { return Plugin::instance().state().channel(sch, cid).name; }

uint64 defaultChannel(uint64 sch)
{
    // one flag per channel; the sorted channel tree (ServerState::channels) is not needed and costs far more
    if (!ts3().getChannelList)
        return 0;
    uint64* ids = nullptr;
    if (ts3().getChannelList(sch, &ids) != ERROR_ok || !ids)
        return 0;
    uint64 found = 0;
    for (uint64* p = ids; *p && !found; ++p) {
        int isDefault = 0;
        if (ts3().getChannelVariableAsInt(sch, *p, CHANNEL_FLAG_DEFAULT, &isDefault) == ERROR_ok && isDefault)
            found = *p;
    }
    ts3().freeMemory(ids);
    return found;
}

QString myNick(uint64 sch)
{
    ServerState& st = Plugin::instance().state();
    return st.client(sch, st.me(sch)).nickname;
}

bool channelExists(uint64 sch, uint64 cid)
{
    if (!cid || !ts3().getChannelList)
        return false;
    uint64* ids = nullptr;
    if (ts3().getChannelList(sch, &ids) != ERROR_ok || !ids)
        return false;
    bool found = false;
    for (uint64* p = ids; *p && !found; ++p)
        found = *p == cid;
    ts3().freeMemory(ids);
    return found;
}

bool isTrusted(uint64 sch, anyID client, const QString& uidHint)
{
    ServerState& st = Plugin::instance().state();
    const ClientInfo c = st.client(sch, client);
    // A client in a channel I am not subscribed to is unknown to the client: use the UID the event carried.
    const QString uid = c.uid.isEmpty() ? uidHint : c.uid;
    return Plugin::instance().trusted().isTrusted(st.serverUid(sch), {uid, c.serverGroups, c.channelGroup});
}

bool someoneElse(uint64 sch, anyID client, const QString& uid)
{
    const QString now = Plugin::instance().state().uid(sch, client);
    return !uid.isEmpty() && !now.isEmpty() && now != uid;
}

void sendNotify(Module* owner, const QString& label, uint64 sch, anyID to, const NotifyAction& a, const QHash<QString, QString>& vars)
{
    if (!a.enabled || a.text.trimmed().isEmpty() || to == 0)
        return;
    QHash<QString, QString> v = vars;
    v.insert(QStringLiteral("me"), myNick(sch));
    const QString text = fillPlaceholders(a.text, v);
    const bool poke = a.kind == NotifyAction::Poke;
    const QString uid = Plugin::instance().state().client(sch, to).uid;  // the client this notice is meant for
    const QString who = vars.value(QStringLiteral("nickname"), i18n("client %1").arg(to));
    AutoSender::instance().send(
        owner, sch,
        [sch, to, poke, text, uid](const QByteArray& rc) {
            if (someoneElse(sch, to, uid))
                return kAutoSkipped;
            IServerApi& api = Plugin::instance().api();
            return poke ? api.poke(sch, to, leftWhole(text, 100), rc) : api.sendPrivate(sch, to, text, rc);
        },
        [sch, label, who, poke](unsigned error, const QString& message) {
            static RateLimiter reported(60000);
            if (error != ERROR_ok && error != ERROR_client_invalid_id && reported.allow(QStringLiteral("%1|%2|%3").arg(sch).arg(label, message), nowMs()))
                printToTab(sch, (poke ? i18n("%1: could not send the poke to %2: %3") : i18n("%1: could not send the message to %2: %3")).arg(i18n(label), who, message));
        });
}

QList<uint64> tabsSeeing(uint64 sch, uint64 channel)
{
    ServerState& st = Plugin::instance().state();
    QList<uint64> out;
    for (uint64 tab : myConnections().sameServer(sch)) {
        int subscribed = 0;
        if (st.myChannel(tab) == channel || (ts3().getChannelVariableAsInt(tab, channel, CHANNEL_FLAG_ARE_SUBSCRIBED, &subscribed) == ERROR_ok && subscribed))
            out << tab;
    }
    return out;
}

QList<uint64> tabsIn(uint64 sch, uint64 channel)
{
    QList<uint64> out;
    for (uint64 tab : myConnections().sameServer(sch))
        if (Plugin::instance().state().myChannel(tab) == channel)
            out << tab;
    return out;
}

QJsonObject globalSection(const QString& key) { return Plugin::instance().settings().global().value(key).toObject(); }

void saveGlobalSection(const QString& key, const QJsonObject& value, bool keepUnknown)
{
    SettingsStore& s = Plugin::instance().settings();
    QJsonObject g = s.global();
    g[key] = keepUnknown ? keepUnknownKeys(g.value(key).toObject(), value) : value;  // keys from a newer version survive
    s.setGlobal(g);
    s.save();
}

QJsonObject serverSection(const QString& serverUid, const QString& key) { return Plugin::instance().settings().server(serverUid).value(key).toObject(); }

void saveServerSection(const QString& serverUid, const QString& key, const QJsonObject& value, bool keepUnknown)
{
    SettingsStore& s = Plugin::instance().settings();
    QJsonObject o = s.server(serverUid);
    o[key] = keepUnknown ? keepUnknownKeys(o.value(key).toObject(), value) : value;
    s.setServer(serverUid, o);
    s.save();
}

}  // namespace doa::prot

#include "core/move_tracker.h"

namespace doa::prot {

MyConnections myConnections()
{
    QList<MyConnections::Tab> tabs;
    uint64* handlers = nullptr;
    if (ts3().getServerConnectionHandlerList && ts3().getServerConnectionHandlerList(&handlers) == ERROR_ok) {
        ServerState& st = Plugin::instance().state();
        for (uint64* p = handlers; *p; ++p) {
            int status = STATUS_DISCONNECTED;
            if (ts3().getConnectionStatus(*p, &status) != ERROR_ok || status < STATUS_CONNECTED || isForeignTab(*p))
                continue;
            const anyID me = st.me(*p);
            tabs.append({*p, st.serverUid(*p), me, st.uid(*p, me), status != STATUS_CONNECTION_ESTABLISHED});
        }
        ts3().freeMemory(handlers);
    }
    return MyConnections(tabs);
}

bool movedByMe(uint64 sch, anyID client, uint64 channel, anyID mover, const MyConnections& conns)
{
    if (conns.isMyClient(sch, mover))
        return true;
    for (uint64 tab : conns.sameServer(sch))
        if (MoveTracker::instance().recent(tab, client, channel))
            return true;
    return MoveTracker::instance().recent(sch, client, channel);
}

}  // namespace doa::prot

#include <QCoreApplication>
#include <QVariant>

namespace doa::prot {

bool isForeignTab(uint64 sch)
{
    const QVariant v = qApp ? qApp->property("doa_foreign_tabs") : QVariant();
    if (!v.isValid())
        return false;
    for (const QVariant& t : v.toList())
        if (t.toULongLong() == sch)
            return true;
    return false;
}

}  // namespace doa::prot
