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

#include <QDialog>
#include <QHash>
#include <QPointer>

namespace doa {

// Kick Old Self settings (global "kickOldSelf"); a section of the General page.
struct KickOldSelfConfig {
    enum Mode { Off = 0, Ask = 1, Automatic = 2 };
    Mode mode = Off;
    QString reason = QStringLiteral("Old connection");

    static KickOldSelfConfig load();
    void save() const;
};

// Kick Old Self: when I connect and another connection with my identity is on the server (a timed-out
// ghost, another PC), it is kicked (after asking, or automatically) and my nickname loses the number TeamSpeak added.
class KickOldSelfModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("kick_old_self"); }
    void shutdown() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onServerError(const ServerErrorEvent& ev) override;

  private:
    // `before`: the clients with my identity when my tab became established (only those can be old connections)
    void check(uint64 sch, const QList<QPair<anyID, QString>>& before, int attempt);
    static bool anyTabStillConnecting();
    static QList<QPair<anyID, QString>> ghostsNow(uint64 sch, const QList<QPair<anyID, QString>>& before);
    void kick(uint64 sch, const QList<QPair<anyID, QString>>& ghosts, const QString& reason);

    QHash<QByteArray, QPair<uint64, QString>> kicks_;  // return code -> (tab, ghost nickname)
    QHash<uint64, QPointer<QDialog>> asking_;          // the open "Kick it?" question per tab ("Ask" mode)
};

}  // namespace doa
