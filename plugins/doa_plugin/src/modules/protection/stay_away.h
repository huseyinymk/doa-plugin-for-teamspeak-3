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
#include "logic/i18n.h"
#include "modules/protection/channel_guard.h"

namespace doa {

// Keeps other clients out of the channel I am in (global key stayAway).
class StayAwayModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("stay_away"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onClientUpdated(uint64 sch, anyID client) override;

    static StayAwayConfig config();
    static void saveConfig(const StayAwayConfig& c);

  private:
    static GuardRule ruleOf(uint64 sch, uint64 channel);  // as it applies to that channel now (not enabled: not at all)
    ChannelGuard guard_{this, I18N_NOOP("Stay Away")};
};

}  // namespace doa
