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
#include "core/server_state.h"

#include "core/logger.h"
#include "core/action_queue.h"
#include "core/server_api.h"
#include "logic/group_parse.h"

#include "core/crash_guard.h"
#include "logic/i18n.h"

#include <QPair>
#include <QTimer>
#include <QVector>
#include <algorithm>

namespace doa {
namespace {

QString takeStr(char* p)
{
    QString s = QString::fromUtf8(p ? p : "");
    if (p)
        ts3().freeMemory(p);
    return s;
}

QString clientStr(uint64 sch, anyID id, size_t flag)
{
    char* p = nullptr;
    return ts3().getClientVariableAsString(sch, id, flag, &p) == ERROR_ok ? takeStr(p) : QString();
}

uint64 clientU64(uint64 sch, anyID id, size_t flag)
{
    uint64 v = 0;
    ts3().getClientVariableAsUInt64(sch, id, flag, &v);
    return v;
}

int clientInt(uint64 sch, anyID id, size_t flag)
{
    int v = 0;
    ts3().getClientVariableAsInt(sch, id, flag, &v);
    return v;
}

ChannelInfo readChannel(uint64 sch, uint64 cid)
{
    ChannelInfo c;
    c.id = cid;
    char* name = nullptr;
    if (ts3().getChannelVariableAsString(sch, cid, CHANNEL_NAME, &name) == ERROR_ok)
        c.name = takeStr(name);
    ts3().getParentChannelOfChannel(sch, cid, &c.parent);
    int pw = 0, def = 0;
    ts3().getChannelVariableAsInt(sch, cid, CHANNEL_FLAG_PASSWORD, &pw);
    ts3().getChannelVariableAsInt(sch, cid, CHANNEL_FLAG_DEFAULT, &def);
    c.password = pw != 0;
    ts3().getChannelVariableAsInt(sch, cid, CHANNEL_NEEDED_TALK_POWER, &c.neededTalkPower);
    c.isDefault = def != 0;
    return c;
}

}  // namespace

ChannelSnapshot ServerState::snapshot(uint64 sch, uint64 cid) const
{
    ChannelSnapshot s;
    s.id = cid;
    ts3().getParentChannelOfChannel(sch, cid, &s.parent);
    ts3().getChannelVariableAsUInt64(sch, cid, CHANNEL_ORDER, &s.order);
    const auto str = [&](size_t flag) {
        char* raw = nullptr;
        return ts3().getChannelVariableAsString(sch, cid, flag, &raw) == ERROR_ok ? takeStr(raw) : QString();
    };
    const auto num = [&](size_t flag) {
        int v = 0;
        ts3().getChannelVariableAsInt(sch, cid, flag, &v);
        return v;
    };
    s.name = str(CHANNEL_NAME);
    s.topic = str(CHANNEL_TOPIC);
    s.description = str(CHANNEL_DESCRIPTION);
    s.phonetic = str(CHANNEL_NAME_PHONETIC);
    s.permanent = num(CHANNEL_FLAG_PERMANENT) != 0;
    s.semiPermanent = num(CHANNEL_FLAG_SEMI_PERMANENT) != 0;
    s.password = num(CHANNEL_FLAG_PASSWORD) != 0;
    s.maxUnlimited = num(CHANNEL_FLAG_MAXCLIENTS_UNLIMITED) != 0;
    s.familyUnlimited = num(CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED) != 0;
    s.familyInherited = num(CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED) != 0;
    s.codec = num(CHANNEL_CODEC);
    s.quality = num(CHANNEL_CODEC_QUALITY);
    s.maxClients = num(CHANNEL_MAXCLIENTS);
    s.maxFamilyClients = num(CHANNEL_MAXFAMILYCLIENTS);
    s.neededTalkPower = num(CHANNEL_NEEDED_TALK_POWER);
    uint64 delay = 0;  // a UInt64 variable: its own getter
    ts3().getChannelVariableAsUInt64(sch, cid, CHANNEL_DELETE_DELAY, &delay);
    s.deleteDelay = static_cast<int>(std::min<uint64>(delay, 0x7FFFFFFF));
    s.latencyFactor = std::clamp(num(CHANNEL_CODEC_LATENCY_FACTOR), 1, 10);
    s.codecUnencrypted = num(CHANNEL_CODEC_IS_UNENCRYPTED) != 0 ? 1 : 0;
    s.bannerUrl = str(CHANNEL_BANNER_GFX_URL);
    s.bannerMode = num(CHANNEL_BANNER_MODE);
    s.iconId = static_cast<qint64>(static_cast<quint32>(num(CHANNEL_ICON_ID)));
    s.taken = QDateTime::currentDateTime();
    return s;
}

bool ServerState::connected(uint64 sch) const
{
    int status = STATUS_DISCONNECTED;
    return sch && ts3().getConnectionStatus && ts3().getConnectionStatus(sch, &status) == ERROR_ok && status == STATUS_CONNECTION_ESTABLISHED;
}

anyID ServerState::me(uint64 sch) const
{
    anyID id = 0;
    ts3().getClientID(sch, &id);
    return id;
}

uint64 ServerState::myChannel(uint64 sch) const
{
    uint64 cid = 0;
    ts3().getChannelOfClient(sch, me(sch), &cid);
    return cid;
}

uint64 ServerState::myDbId(uint64 sch) const { return clientU64(sch, me(sch), CLIENT_DATABASE_ID); }

QString ServerState::serverUid(uint64 sch) const
{
    if (const auto it = serverUidCache_.constFind(sch); it != serverUidCache_.cend())
        return it.value();
    char* p = nullptr;
    const QString uid = ts3().getServerVariableAsString && ts3().getServerVariableAsString(sch, VIRTUALSERVER_UNIQUE_IDENTIFIER, &p) == ERROR_ok ? takeStr(p) : QString();
    if (!uid.isEmpty())  // not known yet while connecting: asked again next time
        serverUidCache_.insert(sch, uid);
    return uid;
}

QString ServerState::serverName(uint64 sch) const
{
    if (const auto it = serverNameCache_.constFind(sch); it != serverNameCache_.cend())
        return it.value();
    char* p = nullptr;
    const QString name = ts3().getServerVariableAsString && ts3().getServerVariableAsString(sch, VIRTUALSERVER_NAME, &p) == ERROR_ok ? takeStr(p) : QString();
    if (!name.isEmpty())
        serverNameCache_.insert(sch, name);
    return name;
}

QString ServerState::nickname(uint64 sch, anyID id) const { return clientStr(sch, id, CLIENT_NICKNAME); }

QString ServerState::uid(uint64 sch, anyID id) const { return clientStr(sch, id, CLIENT_UNIQUE_IDENTIFIER); }

uint64 ServerState::channelOf(uint64 sch, anyID id) const
{
    uint64 cid = 0;
    ts3().getChannelOfClient(sch, id, &cid);
    return cid;
}

bool ServerState::isQuery(uint64 sch, anyID id) const { return clientInt(sch, id, CLIENT_TYPE) == 1; }

ChannelInfo ServerState::channel(uint64 sch, uint64 cid) const { return readChannel(sch, cid); }

QList<ChannelInfo> ServerState::channels(uint64 sch) const
{
    QList<ChannelInfo> all;
    QHash<uint64, uint64> order;  // channel -> id of the channel above it (0 = first)
    uint64* ids = nullptr;
    if (ts3().getChannelList(sch, &ids) != ERROR_ok)
        return all;
    for (uint64* p = ids; *p; ++p) {
        all.append(readChannel(sch, *p));
        uint64 o = 0;
        ts3().getChannelVariableAsUInt64(sch, *p, CHANNEL_ORDER, &o);
        order.insert(*p, o);
    }
    ts3().freeMemory(ids);

    // Children sorted by the "order" chain (each channel names its predecessor): one pass through a
    // (parent, predecessor) -> index map instead of searching the siblings for each position.
    QHash<uint64, QList<int>> children;  // parent -> indexes into `all`, in list order
    QHash<QPair<uint64, uint64>, int> next;  // (parent, predecessor) -> index
    for (int i = 0; i < all.size(); ++i) {
        children[all.at(i).parent].append(i);
        const QPair<uint64, uint64> key{all.at(i).parent, order.value(all.at(i).id)};
        if (!next.contains(key))  // two claiming the same place (broken data): the first in list order
            next.insert(key, i);
    }
    QList<ChannelInfo> out;
    out.reserve(all.size());
    QVector<bool> placed(all.size(), false);
    std::function<void(uint64, int)> walk = [&](uint64 parent, int depth) {
        QList<int> sorted;
        const QList<int> sibs = children.value(parent);
        sorted.reserve(sibs.size());
        uint64 prev = 0;
        int listPos = 0;  // broken chain: the next sibling not placed yet, in list order
        while (sorted.size() < sibs.size()) {
            int i = next.value({parent, prev}, -1);
            if (i < 0 || placed.at(i)) {
                while (placed.at(sibs.at(listPos)))
                    ++listPos;
                i = sibs.at(listPos);
            }
            placed[i] = true;
            sorted.append(i);
            prev = all.at(i).id;
        }
        for (int i : std::as_const(sorted)) {
            ChannelInfo c = all.at(i);
            c.depth = depth;
            out.append(c);
            walk(c.id, depth + 1);
        }
    };
    walk(0, 0);
    return out;
}

ClientInfo ServerState::client(uint64 sch, anyID id) const
{
    ClientInfo c;
    c.id = id;
    c.nickname = clientStr(sch, id, CLIENT_NICKNAME);
    c.uid = clientStr(sch, id, CLIENT_UNIQUE_IDENTIFIER);
    ts3().getChannelOfClient(sch, id, &c.channel);
    c.dbId = clientU64(sch, id, CLIENT_DATABASE_ID);
    c.channelGroup = clientU64(sch, id, CLIENT_CHANNEL_GROUP_ID);
    c.serverGroups = parseIdList(clientStr(sch, id, CLIENT_SERVERGROUPS));
    c.isQuery = clientInt(sch, id, CLIENT_TYPE) == 1;
    c.talker = clientInt(sch, id, CLIENT_IS_TALKER) != 0;
    c.talkPower = clientInt(sch, id, CLIENT_TALK_POWER);
    return c;
}

QList<ClientInfo> ServerState::clients(uint64 sch) const
{
    QList<ClientInfo> out;
    anyID* ids = nullptr;
    if (ts3().getClientList(sch, &ids) != ERROR_ok)
        return out;
    for (anyID* p = ids; *p; ++p)
        out.append(client(sch, *p));
    ts3().freeMemory(ids);
    return out;
}

QString ServerState::serverGroupName(uint64 sch, uint64 id) const
{
    for (const auto& g : serverGroups_.value(sch))
        if (g.id == id)
            return g.name;
    return {};
}

QString ServerState::channelGroupName(uint64 sch, uint64 id) const
{
    for (const auto& g : channelGroups_.value(sch))
        if (g.id == id)
            return g.name;
    return {};
}

void ServerState::refreshGroups(uint64 sch)
{
    groupsResetPending_[sch] = true;
    cgroupsResetPending_[sch] = true;
    ts3().requestServerGroupList(sch, nullptr);
    ts3().requestChannelGroupList(sch, nullptr);
}

void ServerState::onConnectStatus(uint64 sch, int status)
{
    // the tab may be connecting to another server now
    serverUidCache_.remove(sch);
    serverNameCache_.remove(sch);
    if (status == STATUS_CONNECTION_ESTABLISHED) {
        serverName(sch);  // kept from now on: the Event Log names the server when the connection is lost
        refreshGroups(sch);
    } else if (status == STATUS_DISCONNECTED) {
        serverGroups_.remove(sch);
        channelGroups_.remove(sch);
        serverGroupRows_.remove(sch);
        channelGroupRows_.remove(sch);
        // a subscription of this tab will never be acknowledged
        if (subscribeWaiters_.contains(sch))
            onSubscribeFinished(sch);
        // ban lists of this tab will never be answered
        QList<BanListDone> waiting;
        for (int i = banRequests_.size() - 1; i >= 0; --i)
            if (banRequests_[i].sch == sch && !banRequests_[i].sent)
                waiting.prepend(banRequests_.takeAt(i).done);
        for (const BanListDone& d : std::as_const(waiting))
            if (d)
                CrashGuard::run(nullptr, "ban list", [&] { d({}, i18n("disconnected")); });
        for (const BanRequest& r : QList<BanRequest>(banRequests_))
            if (r.sch == sch)
                finishBanRequest(r.rc, i18n("disconnected"));
    }
}

void ServerState::onServerEdited(uint64 sch)
{
    serverNameCache_.remove(sch);
    serverName(sch);
}

namespace {
void putGroup(QList<GroupInfo>& list, const GroupInfo& group)
{
    for (GroupInfo& g : list)
        if (g.id == group.id) {
            g = group;
            return;
        }
    list.append(group);
}
}  // namespace

void ServerState::onServerGroup(uint64 sch, uint64 id, const QString& name, int type)
{
    if (groupsResetPending_.take(sch))
        serverGroups_[sch].clear();
    putGroup(serverGroups_[sch], {id, name, type});  // usable at once, not only after the last row
    putGroup(serverGroupRows_[sch], {id, name, type});
}

void ServerState::onServerGroupListFinished(uint64 sch)
{
    const QList<GroupInfo> rows = serverGroupRows_.take(sch);
    if (!rows.isEmpty())
        serverGroups_[sch] = rows;
}

void ServerState::onChannelGroup(uint64 sch, uint64 id, const QString& name, int type)
{
    if (cgroupsResetPending_.take(sch))
        channelGroups_[sch].clear();
    putGroup(channelGroups_[sch], {id, name, type});
    putGroup(channelGroupRows_[sch], {id, name, type});
}

void ServerState::onChannelGroupListFinished(uint64 sch)
{
    const QList<GroupInfo> rows = channelGroupRows_.take(sch);
    if (!rows.isEmpty())
        channelGroups_[sch] = rows;
}

void ServerState::subscribeAll(uint64 sch, std::function<void()> done)
{
    auto& waiters = subscribeWaiters_[sch];
    waiters.append(std::move(done));
    if (waiters.size() > 1)
        return;  // already requested
    // The server acknowledges the command (return code) after sending all subscription updates;
    // onChannelSubscribeFinishedEvent does not fire when everything is already subscribed.
    Ts3ServerApi api;
    const QByteArray rc = api.createReturnCode();
    subscribeRc_.insert(sch, QString::fromUtf8(rc));
    const unsigned e = ts3().requestChannelSubscribeAll ? ts3().requestChannelSubscribeAll(sch, rc.constData()) : ERROR_undefined;
    if (e != ERROR_ok) {
        // not sent: no answer will come; the waiters are told after this call returned
        subscribeRc_.remove(sch);
        subscribeTimeout_.insert(sch, after(0, [this, sch] { onSubscribeFinished(sch); }, this));
        return;
    }
    subscribeTimeout_.insert(sch, after(5000, [this, sch] { onSubscribeFinished(sch); }, this));  // per-request timeout
}

void ServerState::onSubscribeFinished(uint64 sch)
{
    if (QPointer<QTimer> t = subscribeTimeout_.take(sch))
        t->deleteLater();
    subscribeRc_.remove(sch);
    const auto waiters = subscribeWaiters_.take(sch);
    for (const auto& w : waiters)
        if (w)
            CrashGuard::run(nullptr, "subscription", w);  // outside the module bus: an exception must not escape
}

void ServerState::requestBanList(uint64 sch, BanListDone done)
{
    BanRequest r;
    r.sch = sch;
    r.done = std::move(done);
    // first come, first served per tab: also a request made from another one's callback waits its turn
    const bool busy = banDraining_.contains(sch) ||
                      std::any_of(banRequests_.cbegin(), banRequests_.cend(), [sch](const BanRequest& o) { return o.sch == sch; });
    banRequests_.append(r);
    if (!busy)
        sendBanRequest(banRequests_.size() - 1);
}

void ServerState::sendBanRequest(int index)
{
    BanRequest& r = banRequests_[index];
    r.rc = Ts3ServerApi().createReturnCode();
    r.sent = true;
    const QByteArray rc = r.rc;
    r.timeout = after(banTimeoutMs_, [this, rc] { finishBanRequest(rc, i18n("no complete answer from the server"), true); }, this);
    const unsigned e = ts3().requestBanList ? ts3().requestBanList(r.sch, 0, 0, rc.constData()) : ERROR_undefined;
    if (e != ERROR_ok) {
        const QString why = errorText(e);
        after(0, [this, rc, why] { finishBanRequest(rc, why); }, this);  // reported after this call returned
    }
}

void ServerState::finishBanRequest(const QByteArray& rc, const QString& error, bool timedOut)
{
    const auto it = std::find_if(banRequests_.begin(), banRequests_.end(), [&](const BanRequest& r) { return r.rc == rc && r.sent; });
    if (it == banRequests_.end())
        return;
    BanRequest r = *it;
    banRequests_.erase(it);
    if (r.timeout)
        r.timeout->deleteLater();
    if (!error.isEmpty())
        logWarning(QStringLiteral("state"), QStringLiteral("Ban list incomplete (%1 rows): %2").arg(r.entries.size()).arg(error));
    const uint64 sch = r.sch;
    if (timedOut) {
        // rows of this list may still arrive (they carry no return code): nothing is sent on this tab meanwhile, so
        // they are dropped instead of landing in the next list
        banDraining_.insert(sch);
        after(banDrainMs_, [this, sch] {
            banDraining_.remove(sch);
            sendNextBanRequest(sch);
        }, this);
    }
    if (r.done)  // outside the module bus: an exception must not escape into TeamSpeak's callback
        CrashGuard::run(nullptr, "ban list", [&] { r.done(r.entries, error); });
    if (!timedOut)
        sendNextBanRequest(sch);
}

void ServerState::sendNextBanRequest(uint64 sch)
{
    if (banDraining_.contains(sch))
        return;
    for (const BanRequest& r : std::as_const(banRequests_))
        if (r.sch == sch && r.sent)
            return;  // one is already on its way (e.g. sent from a callback)
    for (int i = 0; i < banRequests_.size(); ++i)
        if (banRequests_[i].sch == sch) {
            sendBanRequest(i);
            return;
        }
}

void ServerState::shutdown()
{
    // no callback may run after the plugin stopped (a mass ban would start from one)
    for (const BanRequest& r : std::as_const(banRequests_))
        if (r.timeout)
            delete r.timeout.data();
    banRequests_.clear();
    banDraining_.clear();
    for (const QPointer<QTimer>& t : std::as_const(subscribeTimeout_))
        delete t.data();
    subscribeTimeout_.clear();
    subscribeWaiters_.clear();
    subscribeRc_.clear();
    serverUidCache_.clear();
    serverNameCache_.clear();
}

void ServerState::onBan(uint64 sch, const BanEntry& ban)
{
    for (auto& r : banRequests_)
        if (r.sch == sch && r.sent) {
            r.entries.append(ban);
            // a long list keeps coming: time the silence, not the whole list (not at every row: starting a timer is slow)
            if (r.timeout && r.timeout->remainingTime() < banTimeoutMs_ * 9 / 10)
                r.timeout->start(banTimeoutMs_);
            return;
        }
}

bool ServerState::onServerError(const ServerErrorEvent& ev)
{
    if (!ev.returnCode.isEmpty() && subscribeRc_.value(ev.sch) == ev.returnCode) {
        onSubscribeFinished(ev.sch);
        return true;
    }
    for (const BanRequest& r : std::as_const(banRequests_)) {
        if (r.sent && QString::fromUtf8(r.rc) == ev.returnCode) {
            // "database empty result set" just means: no bans
            const bool complete = ev.error == ERROR_ok || ev.error == ERROR_database_empty_result;
            finishBanRequest(r.rc, complete ? QString() : (ev.message.isEmpty() ? errorText(ev.error) : ev.message));
            return true;
        }
    }
    return false;
}

}  // namespace doa
