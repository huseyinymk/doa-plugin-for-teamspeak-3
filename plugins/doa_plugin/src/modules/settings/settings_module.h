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

namespace doa {

// "General Options…" (top menu, last entry), Trusted List page and the client menu toggle.
class SettingsModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("settings"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    QList<HotkeySpec> hotkeys() const override;
    void onHotkey(const QString& keyword) override;
};

}  // namespace doa
