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
#include "logic/protection/follow_logic.h"

#include <QHash>
#include <QList>

namespace doa {

// Client menu "Follow / Unfollow": I go wherever the followed client goes (one target per server tab).
class FollowModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("follow"); }
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    struct Entry {
        FollowState state;
        QString nick;
    };
    void toggle(uint64 sch, anyID client);
    void moveMe(uint64 sch, uint64 channel);
    void stop(uint64 sch, const QString& reason);

    QHash<uint64, Entry> follows_;
    struct Move {
        QString rc;
        uint64 sch = 0, channel = 0;
    };
    QList<Move> pending_;  // my follow moves without an answer yet, in send order
};

}  // namespace doa
