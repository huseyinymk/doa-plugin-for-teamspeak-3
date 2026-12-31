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
#include "core/recent_clients.h"

#include <QHash>
#include <QPair>
#include <QSet>

namespace doa {

// Tools > Ban List Manager…; also remembers who left each server since the plugin was loaded (for "Ban from History").
class BanManagerModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("ban_manager"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onClientUpdated(uint64 sch, anyID client) override;
    void onConnectionInfo(uint64 sch, anyID client) override;

  private:
    void rememberAll(uint64 sch);  // everyone in view, and my own identity
    void rememberMe(uint64 sch);
    void remember(uint64 sch, anyID client);
    void rememberIp(uint64 sch, anyID client);
    // Who is in view: TeamSpeak has already forgotten a client when the "left" event arrives (kick, ban). Kept from
    // their first appearance (also by subscription) until they leave view; nicknames follow renames.
    QHash<QPair<uint64, anyID>, RecentClient> seen_;
    // The identities I used on each server (server UID -> UIDs): another tab of mine that leaves is never offered. Kept,
    // because that tab is closed already when the event arrives.
    QHash<QString, QSet<QString>> mine_;
};

}  // namespace doa
