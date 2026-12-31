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
#include "modules/channels/kick_old_self.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/return_codes.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/backup/backup_queue.h"
#include "logic/clients/old_self.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

namespace doa {

namespace {
const QString& sectionKey()
{
    static const QString k = QString::fromLatin1("kickOldSelf");
    return k;
}
ServerState& st() { return Plugin::instance().state(); }
}  // namespace

KickOldSelfConfig KickOldSelfConfig::load()
{
    const QJsonObject o = prot::globalSection(sectionKey());
    KickOldSelfConfig c;
    c.mode = static_cast<Mode>(qBound(0, o.value(QStringLiteral("mode")).toInt(Off), 2));
    c.reason = o.value(QStringLiteral("reason")).toString(c.reason);
    return c;
}

void KickOldSelfConfig::save() const
{
    prot::saveGlobalSection(sectionKey(), {{QStringLiteral("mode"), static_cast<int>(mode)}, {QStringLiteral("reason"), reason}});
}

void KickOldSelfModule::shutdown()
{
    kicks_.clear();
    asking_.clear();  // an open question is closed with the other DOA windows
}

void KickOldSelfModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED) {
        // no answer comes for this tab's kicks any more; a question about it is moot
        forgetTab(kicks_, sch);
        if (const QPointer<QDialog> q = asking_.take(sch))
            q->close();
        return;
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch) || !Plugin::instance().ready() ||
        KickOldSelfConfig::load().mode == KickOldSelfConfig::Off)
        return;
    // Only connections that were there before mine can be "old": the clients with my identity right now.
    QList<QPair<anyID, QString>> before;
    const QString myUid = st().client(sch, st().me(sch)).uid;
    for (const ClientInfo& c : st().clients(sch))
        if (c.uid == myUid && c.id != st().me(sch) && !c.isQuery)
            before.append({c.id, c.nickname});
    if (before.isEmpty())
        return;
    after(2000, [this, sch, before] { check(sch, before, 0); }, this);
}

bool KickOldSelfModule::anyTabStillConnecting()
{
    uint64* handlers = nullptr;
    if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
        return false;
    bool connecting = false;
    for (uint64* p = handlers; *p; ++p) {
        int status = STATUS_DISCONNECTED;
        // (one that is only trying to reach its server is on no server yet)
        if (!prot::isForeignTab(*p) && ts3().getConnectionStatus(*p, &status) == ERROR_ok && status > STATUS_CONNECTING &&
            status != STATUS_CONNECTION_ESTABLISHED)
            connecting = true;
    }
    ts3().freeMemory(handlers);
    return connecting;
}

QList<QPair<anyID, QString>> KickOldSelfModule::ghostsNow(uint64 sch, const QList<QPair<anyID, QString>>& before)
{
    const QList<ClientInfo> clients = st().clients(sch);
    const MyConnections conns = prot::myConnections();
    QList<anyID> mine;
    for (const ClientInfo& c : clients)
        if (conns.isMyClient(sch, c.id))
            mine << c.id;
    QList<QPair<anyID, QString>> out;
    for (anyID id : confirmedGhosts(before, clients, st().client(sch, st().me(sch)).uid, mine))
        out.append({id, st().client(sch, id).nickname});
    return out;
}

void KickOldSelfModule::check(uint64 sch, const QList<QPair<anyID, QString>>& before, int attempt)
{
    const KickOldSelfConfig cfg = KickOldSelfConfig::load();
    if (cfg.mode == KickOldSelfConfig::Off || !st().connected(sch))
        return;
    // another of my tabs may still be loading: it would look like a ghost (looked at again for a while, else nothing is kicked)
    if (anyTabStillConnecting()) {
        if (attempt < 10)
            after(2000, [this, sch, before, attempt] { check(sch, before, attempt + 1); }, this);
        return;
    }
    const QList<QPair<anyID, QString>> ghosts = ghostsNow(sch, before);
    if (ghosts.isEmpty())
        return;
    if (cfg.mode == KickOldSelfConfig::Automatic) {
        kick(sch, ghosts, cfg.reason);
        return;
    }
    if (asking_.value(sch))
        return;  // already asked about this tab
    QStringList names;
    for (const auto& g : ghosts)
        names << g.second;
    const QString server = st().serverName(sch);
    // asked without blocking (no nested event loop): TeamSpeak keeps running while the question is open
    asking_.insert(sch, askYesNoLater(mainWindowWidget(),
                                      i18n("Another connection with your identity is on %1: %2.\n\nKick it from the server?").arg(server, names.join(QStringLiteral(", "))),
                                      true, this, [this, sch, ghosts](bool yes) {
                                          asking_.remove(sch);
                                          if (!yes || !st().connected(sch))
                                              return;
                                          // the answer may come much later: only what is still the same old connection now
                                          kick(sch, ghostsNow(sch, ghosts), KickOldSelfConfig::load().reason);
                                      }));
}

void KickOldSelfModule::kick(uint64 sch, const QList<QPair<anyID, QString>>& ghosts, const QString& reason)
{
    IServerApi& api = Plugin::instance().api();
    for (const auto& g : ghosts) {
        const QByteArray rc = api.createReturnCode();
        const unsigned e = api.kickServer(sch, g.first, reason, rc);
        if (e == ERROR_ok)
            kicks_.insert(rc, {sch, g.second});
        else
            printToTab(sch, i18n("Could not kick your old connection (%1): %2").arg(g.second, errorText(e)));
    }
}

void KickOldSelfModule::onServerError(const ServerErrorEvent& ev)
{
    const auto it = kicks_.find(ev.returnCode.toUtf8());
    if (it == kicks_.end())
        return;
    const auto [sch, ghostNick] = it.value();
    kicks_.erase(it);
    if (ev.error != ERROR_ok) {
        printToTab(sch, isPermissionError(ev.error, ev.failedPermissionId)
                            ? i18n("Could not kick your old connection (%1): you are not allowed to kick on this server.").arg(ghostNick)
                            : i18n("Could not kick your old connection (%1): %2").arg(ghostNick, ev.message));
        return;
    }
    printToTab(sch, i18n("Your old connection (%1) was kicked.").arg(ghostNick));
    logInfo(id(), QStringLiteral("Kicked my old connection %1").arg(ghostNick));
    // the nickname is free now: drop the number TeamSpeak added to mine
    after(1500, [sch, ghostNick] {
        if (!st().connected(sch))
            return;
        const QString wanted = restoredNickname(st().client(sch, st().me(sch)).nickname, ghostNick);
        if (wanted.isEmpty())
            return;
        if (ts3().setClientSelfVariableAsString(sch, CLIENT_NICKNAME, wanted.toUtf8().constData()) == ERROR_ok)
            ts3().flushClientSelfUpdates(sch, nullptr);
    }, this);
}

}  // namespace doa
