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

#include "ui/settings_window.h"

class QCheckBox;
class QLabel;
class QSpinBox;

namespace doa {

class ServerScopeWidget;

// Settings page "Chat Logger" (page_chatlog): "enabled", "logOwn", "maxRows" (thousands, 0 = unlimited),
// "maxDays" (0 = keep), server scope, label "stats", button "openLog".
class ChatLoggerPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit ChatLoggerPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;

  private:
    QCheckBox* enabled_ = nullptr;
    QCheckBox* logOwn_ = nullptr;
    QSpinBox* maxRows_ = nullptr;
    QSpinBox* maxDays_ = nullptr;
    ServerScopeWidget* scope_ = nullptr;
    QLabel* stats_ = nullptr;
};

}  // namespace doa
