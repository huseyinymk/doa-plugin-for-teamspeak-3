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
#include "logic/i18n.h"
#include "modules/protection/channel_guard.h"

#include <QMap>
#include <QPointer>

namespace doa {

// Per-channel guard rules (server file key antiChannelJoin.rules), edited from the channel context menu.
class AntiChannelJoinModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("anti_channel_join"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onClientUpdated(uint64 sch, anyID client) override;

    static QMap<uint64, GuardRule> rules(const QString& serverUid);
    static GuardRule rule(const QString& serverUid, uint64 channel);  // disabled default if none
    static GuardRule ruleOf(uint64 sch, uint64 channel);
    // The channel has an enabled rule and this module applies it (Stay Away leaves the channel to it then). False once
    // CrashGuard disabled the module: nobody applies the rule.
    static bool guards(const QString& serverUid, uint64 channel);
    static void saveRules(const QString& serverUid, const QMap<uint64, GuardRule>& rules);

  private:
    static inline QPointer<AntiChannelJoinModule> instance_;
    ChannelGuard guard_{this, I18N_NOOP("Anti Channel Join")};
};

}  // namespace doa
