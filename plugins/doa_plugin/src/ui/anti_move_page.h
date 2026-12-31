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

namespace doa {

class ServerScopeWidget;
class NotifyActionWidget;
class ChannelChecklist;

class AntiMovePage : public SettingsPage {
    Q_OBJECT
  public:
    explicit AntiMovePage(QWidget* parent = nullptr);
    void load() override;
    void apply() override;
    void channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew) override;

  private:
    QCheckBox* enabled_ = nullptr;
    ServerScopeWidget* scope_ = nullptr;
    QCheckBox* exemptTrusted_ = nullptr;
    QCheckBox* onKick_ = nullptr;
    ChannelChecklist* allowed_ = nullptr;
    QLabel* allowedNote_ = nullptr;
    NotifyActionWidget* notify_ = nullptr;
    QString serverUid_;
};

}  // namespace doa
