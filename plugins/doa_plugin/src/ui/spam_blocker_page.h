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

#include "logic/protection/configs.h"
#include "ui/settings_window.h"

#include <QPointer>

class QCheckBox;
class QPlainTextEdit;
class QSpinBox;
class QTreeWidget;
class QTabWidget;
class QPushButton;
class QTimer;

namespace doa {

class ServerScopeWidget;
class NotifyActionWidget;

// The same rule fields for one message type (Pokes / Private / Channel / Server tab).
class SpamTypeRulesWidget : public QWidget {
    Q_OBJECT
  public:
    explicit SpamTypeRulesWidget(QWidget* parent = nullptr);
    void setRules(const SpamTypeRules& r);
    SpamTypeRules rules() const;

  private:
    void updateEnabled();
    QCheckBox* blockAll_ = nullptr;
    QCheckBox* blockEmpty_ = nullptr;
    QCheckBox* blockLong_ = nullptr;
    QSpinBox* maxLength_ = nullptr;
    QCheckBox* blockDuplicates_ = nullptr;
    QSpinBox* duplicateSeconds_ = nullptr;
    QCheckBox* blockFlood_ = nullptr;
    QSpinBox* floodCount_ = nullptr;
    QSpinBox* floodSeconds_ = nullptr;
    QPlainTextEdit* blockedWords_ = nullptr;
};

class SpamBlockerPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit SpamBlockerPage(QWidget* parent = nullptr);
    ~SpamBlockerPage() override;
    void load() override;
    void apply() override;

    // Opens the settings window on the "Recently Blocked" tab.
    static void showRecentlyBlocked();

  private:
    void refreshBlocked();
    void updateButtons();
    void showSelected();
    void trustSelected();
    QTabWidget* tabs_ = nullptr;
    QWidget* recentTab_ = nullptr;
    QPushButton* showBtn_ = nullptr;
    QPushButton* copyBtn_ = nullptr;
    QPushButton* trustBtn_ = nullptr;
    QCheckBox* noteIncludesText_ = nullptr;
    static inline QPointer<SpamBlockerPage> instance_;
    QCheckBox* enabled_ = nullptr;
    ServerScopeWidget* scope_ = nullptr;
    QCheckBox* exemptTrusted_ = nullptr;
    SpamTypeRulesWidget* pokes_ = nullptr;
    SpamTypeRulesWidget* privateMsgs_ = nullptr;
    SpamTypeRulesWidget* channelMsgs_ = nullptr;
    SpamTypeRulesWidget* serverMsgs_ = nullptr;
    QCheckBox* noteInChat_ = nullptr;
    NotifyActionWidget* autoReply_ = nullptr;
    QTreeWidget* blocked_ = nullptr;
    QTimer* refreshTimer_ = nullptr;  // coalesces list rebuilds during a flood
};

}  // namespace doa
