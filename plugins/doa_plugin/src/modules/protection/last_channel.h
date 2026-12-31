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

#include <QHash>
#include <QPair>

namespace doa {

// "Return to Last Channel" (top menu + hotkey): goes back to the channel I was in before my last move.
class LastChannelModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("last_channel"); }
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    void returnNow(uint64 sch);
    void moveTo(uint64 sch, uint64 channel, const QString& password);
    void askAndReturn(uint64 sch, uint64 channel, const QString& name);  // asks for the channel's password (modal), then goes

    QHash<uint64, uint64> last_;                     // tab -> previous channel
    bool asking_ = false;                            // a password dialog is open
    QHash<QString, QPair<uint64, uint64>> pending_;  // return code -> (tab, channel)
};

}  // namespace doa
