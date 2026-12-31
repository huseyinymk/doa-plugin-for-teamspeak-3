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
#include "logic/friends/friend_list.h"

#include <QHash>

namespace doa {

// Friend Notifier: friends by UID (added from the client menu or by hand, online or not). When a friend
// joins (or is already there when I connect) one of my servers: chat line, sound, Windows notification; leaving is
// optional. "Last seen" comes from the Client Database. Settings page "Friend Notifier", Tools > Friends….
class FriendNotifierModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("friend_notifier"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;

    static FriendsConfig load();
    static void save(const FriendsConfig& c);

  private:
    void notify(uint64 sch, const QString& uid, const QString& nickname, bool joined, const QString& where);
    void toggleFriend(uint64 sch, anyID client);
    // The friends visible in a tab: announced as online (after connecting), or only remembered (so their leaving
    // can be told) when they were there before (plugin enabled while connected, friend added meanwhile).
    void scan(uint64 sch, bool announce);
    void scanAllTabs();

    FriendsConfig config_;
    QHash<QString, qint64> lastNotified_;  // friendNotifyKey -> time
    FriendPresence presence_;
};

}  // namespace doa
