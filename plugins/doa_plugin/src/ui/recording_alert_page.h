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
class QRadioButton;

namespace doa {

class NotifyActionWidget;
class ServerScopeWidget;

// Settings page "Recording Alert" (page_recording): "enabled", "scopeChannel"/"scopeServer", server scope,
// "chatLine", "sound", "tray", recorder notification (notifyEnabled/notifyKind/notifyText), "notifyStop"; "muteMic"
// (also without "enabled"); "exemptTrusted".
class RecordingAlertPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit RecordingAlertPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;

  private:
    QCheckBox* enabled_ = nullptr;
    QRadioButton* myChannel_ = nullptr;
    QRadioButton* wholeServer_ = nullptr;
    ServerScopeWidget* scope_ = nullptr;
    QCheckBox* chatLine_ = nullptr;
    QCheckBox* sound_ = nullptr;
    QCheckBox* tray_ = nullptr;
    NotifyActionWidget* notify_ = nullptr;
    QCheckBox* muteMic_ = nullptr;
    QCheckBox* notifyStop_ = nullptr;
    QCheckBox* exemptTrusted_ = nullptr;
};

}  // namespace doa
