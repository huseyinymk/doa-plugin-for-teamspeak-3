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

#include <QSet>

class QTreeWidget;
class QLabel;

namespace doa {

// Trusted List editor: clients (all servers), server groups and channel groups (current server).
class TrustedPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit TrustedPage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;

  private:
    // The list changed while the page is open (the mass action picker, "Trust Sender", the client menu…).
    void clientChanged(const QString& uid, const QString& nickname, bool trusted);
    QTreeWidget* clients_ = nullptr;
    QTreeWidget* serverGroups_ = nullptr;
    QTreeWidget* channelGroups_ = nullptr;
    QLabel* serverNote_ = nullptr;
    QSet<QString> removed_;  // taken out here, not applied yet
    QString serverUid_;
};

}  // namespace doa
