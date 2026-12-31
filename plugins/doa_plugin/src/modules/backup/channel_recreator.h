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
#include "logic/backup/recreate_order.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QTimer>
#include <functional>

namespace doa {

// Creates deleted channels again, one after another: channel (settings + description + password) -> wait until the server
// announces it -> its permissions in chunks of 50 (one by one when a chunk is refused) -> next channel. One request at
// a time: the next one is sent after the answer (and the gap of Flood Protection), and every request has its own time
// limit. A flood error sends the same request again later and puts a longer gap between all that follow.
class ChannelRecreator : public QObject {
    Q_OBJECT
  public:
    struct Item {
        ChannelSnapshot s;
        QString key;       // ChannelBackupModule::key
        QString password;  // empty: created without one
    };
    struct Result {
        QStringList recreatedKeys;
        QHash<uint64, uint64> oldToNew;
        QList<ChannelSnapshot> recreated;  // snapshots of the created ones (old ids)
        int withoutPassword = 0, permFailures = 0, noPerms = 0;
        QStringList failures;  // "Name (reason)"
        QStringList topLevel;  // created at the top level: the parent is gone
    };

    // `items` in creation order (parents first), for the server `serverUid` (the tab may reconnect to another one: then
    // nothing more is created). `context`: the ids earlier runs recreated and where gone channels were (newIds, known).
    ChannelRecreator(uint64 sch, const QString& serverUid, QList<Item> items, RecreateContext context, std::function<void(const Result&)> done,
                     QObject* parent);
    void start();
    uint64 sch() const { return sch_; }
    void setRequestGapMs(int ms) { gapMs_ = ms; }  // Flood Protection: at least this long between two requests
    int requestGapMs() const { return gapMs_; }  // grows after a flood error, never shrinks
    void setAnswerTimeoutMs(int ms) { answerTimeoutMs_ = ms; }  // tests
    void setFloodRetryMs(int ms) { floodRetryMs_ = ms; }        // tests

    void onChannelCreated(uint64 sch, uint64 channel, uint64 parent, anyID invoker);
    void onServerError(const ServerErrorEvent& ev);
    // The user cancelled: the channel that is on its way still gets its permissions (the server creates it anyway), the
    // ones after it are not created.
    void cancel() { cancelled_ = true; }
    // The plugin stops: nothing more is sent, and `done` gets what was created so far (the rest as failed).
    void abandon();

  private:
    void paced(int ms, std::function<void()> fn);  // fn after that gap, unless nothing is to be sent any more
    void slowDown();                   // the server reported flooding
    void next();                       // sends the next item that can be sent; a loop, so failed items never recurse
    bool sendCreate(QString* error);   // false: not sent (the reason in *error)
    void created(uint64 channel);
    uint64 findCreated() const;        // a channel matching the current item that exists now (0 = none)
    void fail(const QString& reason);  // the current item failed (asynchronously): on to the next
    void recordFailure(const QString& reason);
    void sendNextPerms();              // the next of permQueue_, or on to the next item
    void permsAnswered(bool ok, bool flood);
    void stopFrom(int first);          // the items from that one on are not created any more
    void givePermsUp();                // what is left of this channel's permissions counts as not restored
    void finish();
    void armTimeout(std::function<void()> onTimeout);
    void stopTimeout();
    void readTree();                   // the channels as they are now (context_.existing, paths)
    bool sameServer() const;           // still connected to the server this run is for

    uint64 sch_;
    QString serverUid_;
    QList<Item> items_;
    RecreateContext context_;
    QHash<uint64, uint64> parentNow_;  // existing channel -> its parent (from readTree)
    std::function<void(const Result&)> done_;
    Result result_;
    int index_ = -1;
    bool cancelled_ = false;
    int answerTimeoutMs_ = 10000, floodRetryMs_ = 3000, gapMs_ = 0;
    QSet<uint64> failedOld_;
    // current channel
    QByteArray createRc_;
    uint64 expectParent_ = 0, newId_ = 0;
    QSet<uint64> existedBefore_;  // channels that existed when the current item was sent
    QList<QList<ChannelPerm>> permQueue_;  // permissions not sent yet, one request each
    QByteArray permRc_;                    // the request waiting for its answer…
    QList<ChannelPerm> permsSent_;         // …and what it sets
    QPointer<QTimer> timeout_;
};

}  // namespace doa
