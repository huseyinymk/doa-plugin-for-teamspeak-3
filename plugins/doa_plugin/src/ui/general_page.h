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
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace doa {

// General Options: Flood Protection, Channel Ban group (current server), backup/restore.
class GeneralPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit GeneralPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;

  protected:
    void showEvent(QShowEvent* ev) override;
    void changeEvent(QEvent* ev) override;

  private:
    void refreshGithubIcons();  // GitHub's mark in the color of the buttons' text

    QComboBox* language_ = nullptr;     // "language"
    QCheckBox* flood_ = nullptr;
    QSpinBox* interval_ = nullptr;
    QComboBox* banGroup_ = nullptr;
    QComboBox* kickMode_ = nullptr;     // "kickOldSelfMode"
    QLineEdit* kickReason_ = nullptr;   // "kickOldSelfReason"
    QCheckBox* updateCheck_ = nullptr;
    QList<QPushButton*> github_;        // "sourceCode", "profile"
    QLabel* serverLabel_ = nullptr;
    QString serverUid_;
};

}  // namespace doa
