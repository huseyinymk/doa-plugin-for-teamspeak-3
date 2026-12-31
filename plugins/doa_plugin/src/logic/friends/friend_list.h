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

#include "teamspeak/public_definitions.h"

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <optional>

namespace doa {

struct Friend {
    QString uid, label;  // label optional
};

// Friend Notifier settings (global "friends").
struct FriendsConfig {
    QList<Friend> friends;
    bool chatLine = true, sound = true, tray = true;
    bool notifyLeave = false;
    bool subscribeAll = false;  // subscribe to every channel on connect so friends in other channels are visible

    bool isFriend(const QString& uid) const;
    QString labelFor(const QString& uid, const QString& nickname) const;  // the label, else the nickname
    QJsonObject toJson() const;
    static FriendsConfig fromJson(const QJsonObject& o);  // trims, drops empty UIDs and duplicates (first wins)
};

// One notification per key per 60 s (a join is seen by each of my tabs on that server).
bool shouldNotify(const QString& key, qint64 nowMs, QHash<QString, qint64>& lastNotified);
// The key of a note: per server, friend and join/leave (my tabs on one server share it; another server is another note).
QString friendNotifyKey(const QString& serverUid, const QString& uid, bool joined);

// What a client's move means for me. `visibility` is TeamSpeak's (a client can also come from, or go to, a channel I
// do not see: they were online before, or still are). bySubscription: I (un)subscribed to the channel, nobody moved.
enum class Sighting {
    None,       // moved between channels I see
    Joined,     // connected to the server
    CameInView, // online before, visible from now on
    OutOfView,  // still online as far as I know, not visible any more (their client id may be reused unseen)
    Left        // disconnected, kicked or banned
};
Sighting sightingOf(uint64 oldChannel, uint64 newChannel, int visibility, bool bySubscription);

// Which friends are visible in which of my tabs, so a "left" note names the person who really left.
class FriendPresence {
  public:
    struct Who {
        QString uid, nickname;
    };
    // A client became visible. Whatever was remembered under (tab, client) goes first: TeamSpeak reuses client ids.
    void appeared(uint64 tab, anyID client, const QString& uid, const QString& nickname, bool isFriend);
    // The client left: the friend it was (if any), now forgotten.
    std::optional<Who> left(uint64 tab, anyID client);
    void forget(uint64 tab, anyID client);  // out of view without leaving (its channel was unsubscribed)
    void forgetUid(const QString& uid);     // no longer a friend
    void clearTab(uint64 tab);              // disconnected

  private:
    QHash<QPair<uint64, anyID>, Who> present_;
};

}  // namespace doa
