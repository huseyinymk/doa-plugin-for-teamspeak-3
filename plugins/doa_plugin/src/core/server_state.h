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
#pragma once

#include "core/module.h"
#include "logic/backup/channel_snapshot.h"
#include "logic/bans/ban_entry.h"

#include <QHash>
#include <QSet>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QString>
#include <functional>

namespace doa {

struct ChannelInfo {
    uint64 id = 0, parent = 0;
    QString name;
    bool password = false, isDefault = false;
    int neededTalkPower = 0;
    int depth = 0;
};

struct ClientInfo {
    anyID id = 0;
    QString nickname, uid;
    uint64 channel = 0, dbId = 0, channelGroup = 0;
    QList<uint64> serverGroups;
    bool isQuery = false, talker = false;
    int talkPower = 0;
};

struct GroupInfo {
    uint64 id = 0;
    QString name;
    int type = 1;  // 0 template, 1 regular, 2 query
};

// BanEntry: logic/bans/ban_entry.h

// Read-side view of a server connection, built on the TeamSpeak client API plus a few cached lists.
class ServerState : public QObject {
    Q_OBJECT
  public:
    bool connected(uint64 sch) const;
    anyID me(uint64 sch) const;
    uint64 myChannel(uint64 sch) const;
    uint64 myDbId(uint64 sch) const;
    // Cached per tab (asked for on almost every event): dropped when the tab's connection status changes, the name
    // also when the server is edited.
    QString serverUid(uint64 sch) const;
    QString serverName(uint64 sch) const;

    // Cheap single values (client() reads about ten variables).
    QString nickname(uint64 sch, anyID id) const;
    QString uid(uint64 sch, anyID id) const;
    uint64 channelOf(uint64 sch, anyID id) const;
    bool isQuery(uint64 sch, anyID id) const;

    QList<ChannelInfo> channels(uint64 sch) const;  // tree order (depth-first, TeamSpeak sort order)
    ChannelInfo channel(uint64 sch, uint64 cid) const;
    QList<ClientInfo> clients(uint64 sch) const;    // everyone visible, including me and query clients
    ClientInfo client(uint64 sch, anyID id) const;
    // A channel's settings as TeamSpeak knows them (description: the cached one; permissions not included).
    ChannelSnapshot snapshot(uint64 sch, uint64 cid) const;

    QList<GroupInfo> serverGroups(uint64 sch) const { return serverGroups_.value(sch); }
    QList<GroupInfo> channelGroups(uint64 sch) const { return channelGroups_.value(sch); }
    QString serverGroupName(uint64 sch, uint64 id) const;
    QString channelGroupName(uint64 sch, uint64 id) const;

    // Asynchronous helpers (completion through return codes / events, with timeouts).
    // `done` runs once the subscription finished or could not be made (not sent, timed out, disconnected), always
    // after this call returned.
    void subscribeAll(uint64 sch, std::function<void()> done);
    // The server's ban list. `error` is empty for the complete list; otherwise what arrived is not the whole list
    // (no permission, flood, timeout, disconnected). One request per tab at a time (ban rows carry no return code).
    using BanListDone = std::function<void(const QList<BanEntry>& entries, const QString& error)>;
    void requestBanList(uint64 sch, BanListDone done);
    void setBanListTimeoutMs(int ms) { banTimeoutMs_ = ms; }  // silence after the last row
    void setBanListDrainMs(int ms) { banDrainMs_ = ms; }      // after a timeout: late rows are dropped this long
    void shutdown();  // drops every pending request (no callback after the plugin stopped)
    void refreshGroups(uint64 sch);

    // Event input (from exports via Plugin)
    void onConnectStatus(uint64 sch, int status);
    void onServerEdited(uint64 sch);
    // A group list arrives row by row, also unasked when a group was added, renamed or deleted; its end makes the rows
    // the whole list (a deleted group is simply not in it).
    void onServerGroup(uint64 sch, uint64 id, const QString& name, int type);
    void onServerGroupListFinished(uint64 sch);
    void onChannelGroup(uint64 sch, uint64 id, const QString& name, int type);
    void onChannelGroupListFinished(uint64 sch);
    void onBan(uint64 sch, const BanEntry& ban);
    void onSubscribeFinished(uint64 sch);
    bool onServerError(const ServerErrorEvent& ev);  // true if the return code was ours

  private:
    mutable QHash<uint64, QString> serverUidCache_, serverNameCache_;
    QHash<uint64, QList<GroupInfo>> serverGroups_, channelGroups_;
    QHash<uint64, QList<GroupInfo>> serverGroupRows_, channelGroupRows_;  // of the list now arriving
    QHash<uint64, bool> groupsResetPending_, cgroupsResetPending_;
    QHash<uint64, QList<std::function<void()>>> subscribeWaiters_;
    QHash<uint64, QString> subscribeRc_;
    QHash<uint64, QPointer<QTimer>> subscribeTimeout_;
    struct BanRequest {
        QByteArray rc;
        uint64 sch = 0;
        QList<BanEntry> entries;
        BanListDone done;
        QPointer<QTimer> timeout;
        bool sent = false;
    };
    void sendBanRequest(int index);
    void finishBanRequest(const QByteArray& rc, const QString& error, bool timedOut = false);
    void sendNextBanRequest(uint64 sch);
    QSet<uint64> banDraining_;  // tabs whose last list timed out: late rows are dropped for a moment
    QList<BanRequest> banRequests_;
    int banTimeoutMs_ = 8000;
    int banDrainMs_ = 3000;
};

}  // namespace doa
