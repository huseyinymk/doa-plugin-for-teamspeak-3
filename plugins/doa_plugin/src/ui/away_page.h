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

#include "teamspeak/public_definitions.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QRadioButton;
class QSpinBox;

namespace doa {

class ServerScopeWidget;

// Settings page "Away and Auto Reply" (page_away).
// Away: "autoAway", "idleMinutes", "onLock", "message", "muteMic", "muteSpeakers", "moveToAfk", "afkChannel" (for the
// current server), "returnToChannel", server scope.
// Auto Reply: "replyEnabled", "replyPrivate", "replyPokes", "modeAway"/"modeAlways", "awayText", "normalText",
// "oncePerAway", "exemptTrusted".
class AwayPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit AwayPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;
    void channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew) override;

  private:
    void fillAfkChannels(uint64 current);
    QCheckBox* autoAway_ = nullptr;
    QSpinBox* idleMinutes_ = nullptr;
    QCheckBox* onLock_ = nullptr;
    QLineEdit* message_ = nullptr;
    QCheckBox* muteMic_ = nullptr;
    QCheckBox* muteSpeakers_ = nullptr;
    QCheckBox* moveToAfk_ = nullptr;
    QComboBox* afkChannel_ = nullptr;
    QLabel* afkServer_ = nullptr;
    QCheckBox* returnToChannel_ = nullptr;
    ServerScopeWidget* scope_ = nullptr;
    QCheckBox* replyEnabled_ = nullptr;
    QCheckBox* replyPrivate_ = nullptr;
    QCheckBox* replyPokes_ = nullptr;
    QRadioButton* modeAway_ = nullptr;
    QRadioButton* modeAlways_ = nullptr;
    QLineEdit* awayText_ = nullptr;
    QLineEdit* normalText_ = nullptr;
    QCheckBox* oncePerAway_ = nullptr;
    QCheckBox* exemptTrusted_ = nullptr;
    uint64 sch_ = 0;  // the tab and server the page was opened on
    QString serverUid_;
    uint64 afkShown_ = 0;  // the AFK channel as loaded (0: none): stored only when changed here
};

}  // namespace doa
