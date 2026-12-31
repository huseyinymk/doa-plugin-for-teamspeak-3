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

#include <QHash>
#include <QMap>
#include <QPointer>
#include <QSet>

class QCheckBox;
class QLabel;
class QListWidget;

namespace doa {

class GuardRuleWidget;

// Lists the current server's channels with their Anti Channel Join rule; edits one rule at a time.
class AntiChannelJoinPage : public SettingsPage {
    Q_OBJECT
  public:
    explicit AntiChannelJoinPage(QWidget* parent = nullptr);
    ~AntiChannelJoinPage() override;
    void load() override;
    void reload() override;
    void apply() override;
    void channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew) override;

    // Opens the settings window on this page with `channel` of server `sch` selected.
    static void openFor(uint64 sch, uint64 channel);

  private:
    void loadServer(uint64 sch);
    void selectChannel(uint64 channel);
    void rebuildChannelList();
    void storeCurrent();
    void showCurrent();
    void refreshLabels();

    QLabel* serverNote_ = nullptr;
    QListWidget* channels_ = nullptr;
    QCheckBox* enabled_ = nullptr;
    GuardRuleWidget* rule_ = nullptr;
    uint64 sch_ = 0;
    QString serverUid_;
    QMap<uint64, GuardRule> rules_;
    QHash<QString, QMap<uint64, GuardRule>> edited_;  // other servers' unapplied rules (server uid -> rules)
    QHash<QString, QSet<uint64>> orphans_;            // rules whose channel no longer exists (server uid -> channels)
    uint64 current_ = 0;
    bool showing_ = false;

    static uint64 pendingSch_;
    static uint64 pendingChannel_;
    static QPointer<AntiChannelJoinPage> instance_;
};

}  // namespace doa
