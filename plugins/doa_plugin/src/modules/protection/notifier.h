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
#include "logic/protection/configs.h"
#include "logic/protection/rate_limiter.h"

#include <QHash>
#include <QMap>
#include <QPair>
#include <QSet>

namespace doa {

// Channel Notifier: tells me when someone joins (or leaves) a watched channel (server file key notifier.rules).
class NotifierModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("notifier"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;

    static QMap<uint64, NotifierRule> rules(const QString& serverUid);
    static void saveRules(const QString& serverUid, const QMap<uint64, NotifierRule>& rules);
    // Plays the rule's sound (or TeamSpeak's default join/leave sound) in tab `sch`.
    static void playSound(uint64 sch, const QString& file, bool joined);

  private:
    static NotifierRule rule(const QString& serverUid, uint64 channel);  // switched off if there is none
    void handleMove(const ClientMoveEvent& ev);
    void notify(const ClientMoveEvent& ev, uint64 channel, const NotifierRule& rule, bool joined);
    void seed(uint64 sch);
    void remember(uint64 sch, anyID client);

    RateLimiter cooldown_{60000};
    // (tab, client) -> (nickname, uid) of every client in view: a client who leaves (kicked, banned, disconnected)
    // may already be unknown to TeamSpeak when the event arrives
    QHash<QPair<uint64, anyID>, QPair<QString, QString>> seen_;
    QSet<uint64> seeded_;  // tabs whose clients already in view were put into seen_
};

}  // namespace doa
