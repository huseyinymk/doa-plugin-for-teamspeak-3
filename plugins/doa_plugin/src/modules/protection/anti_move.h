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
#include "logic/protection/anti_move_brake.h"
#include "logic/protection/configs.h"
#include "logic/protection/rate_limiter.h"

#include <QHash>

namespace doa {

// Returns you to your channel when someone else moves you (optionally also after a channel kick).
class AntiMoveModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("anti_move"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;

    static AntiMoveConfig config();
    static void saveConfig(const AntiMoveConfig& c);
    static QList<uint64> allowedChannels(const QString& serverUid);
    static void saveAllowedChannels(const QString& serverUid, const QList<uint64>& ids);

  private:
    RateLimiter notifyLimit_{10000};
    RateLimiter errorLimit_{30000};
    struct Open {
        uint64 home = 0, movedTo = 0;
    };
    QHash<uint64, Open> returning_;  // tab -> the return under way: moved again meanwhile, home stays home
    AntiMoveBrake brake_;  // another automatic mover fighting back: pause instead of an endless loop
};

}  // namespace doa
