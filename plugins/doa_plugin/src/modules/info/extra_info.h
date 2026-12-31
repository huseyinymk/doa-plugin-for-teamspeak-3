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

#include <QHash>
#include <QPair>
#include <QSet>

namespace doa {

// "DOA Plugin Extra Info" in TeamSpeak's info panel (global key extraInfo = {disabled: [field keys], raw: bool}).
class ExtraInfoModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("extra_info"); }
    void init() override;
    QString infoText(uint64 sch, uint64 id, PluginItemType type) override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onConnectionInfo(uint64 sch, anyID client) override;
    void onClientUpdated(uint64 sch, anyID client) override;
    void onServerUpdated(uint64 sch) override;

    static QSet<QString> disabledFields();
    static bool rawEnabled();
    static void save(const QSet<QString>& disabled, bool raw);

  private:
    QString channelText(uint64 sch, uint64 channel, const QSet<QString>& enabled, bool raw);
    QString clientText(uint64 sch, anyID client, const QSet<QString>& enabled, bool raw);
    QString serverText(uint64 sch, const QSet<QString>& enabled, bool raw);

    // What was asked about a client, when, and whether the answer is still to come (the panel is refreshed for that one
    // only: TeamSpeak's own windows cause the same events, its Connection Info window once a second).
    struct Asked {
        qint64 infoAt = 0, varsAt = 0;
        bool infoPending = false, varsPending = false;
    };
    void askAbout(uint64 sch, anyID client, bool connectionInfo, bool variables);

    QHash<QPair<uint64, anyID>, Asked> asked_;         // (tab, client)
    QHash<uint64, qint64> serverVarsAsked_;            // tab -> when requestServerVariables was sent
    QHash<uint64, QPair<qint64, qint64>> uptimeSeen_;  // tab -> (uptime value, when that value arrived)
};

}  // namespace doa
