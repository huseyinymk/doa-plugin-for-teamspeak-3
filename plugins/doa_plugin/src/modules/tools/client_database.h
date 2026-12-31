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

#include "core/client_db.h"
#include "core/module.h"

#include <QHash>
#include <QPair>
#include <QTimer>

namespace doa {

// Client Database: every client seen on my servers is recorded in doa-plugin/clients.db (nicknames with
// first/last seen per server); client menu "Nickname History…" and "Client Notes…"; notes show in the info panel.
// The database is also used by Find Client and Friend Notifier.
// A client is written when they appear, when their nickname changes and when they leave (last seen); other updates
// (mute, away…) read only the nickname. Clients not seen for ClientDb::kRetentionDays lose their history (checked daily; clients with a note or tags stay).
class ClientDatabaseModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("client_database"); }
    void init() override;
    void shutdown() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientMove(const ClientMoveEvent& ev) override;
    void onClientUpdated(uint64 sch, anyID client) override;
    QString infoText(uint64 sch, uint64 id, PluginItemType type) override;

    static ClientDb* db();  // null before init / after shutdown
    static void recordClient(uint64 sch, anyID client);  // reads the client now (Nickname History)
    static void recordEveryoneHere();                    // before "last seen" is shown: who is here is seen now
    // Called every few seconds. After a gap the PC slept: who was here was seen until the last call before it.
    void noteTime(const QDateTime& now = QDateTime::currentDateTime());

  private:
    void startPrune();
    struct Known {
        QString uid, nickname;
    };
    void see(uint64 sch, anyID client);           // appeared: read and record
    void write(uint64 sch, const Known& k, const QDateTime& at = QDateTime::currentDateTime());  // a sighting
    void writeAll(const QDateTime& at = QDateTime::currentDateTime());
    void seeEveryTab();
    void seeAll(uint64 sch);
    void forgetTab(uint64 sch);                    // last seen now for everyone of that tab
    QPair<QString, QString> server(uint64 sch);    // uid, name (cached per tab)

    QTimer flush_{this}, pruneStep_{this}, pruneDaily_{this};
    QDateTime lastTime_ = QDateTime::currentDateTime();
    QDateTime pruneCutoff_;
    QString pruneCursor_;
    int pruned_ = 0;
    QHash<QPair<uint64, anyID>, Known> known_;
    QHash<uint64, QPair<QString, QString>> servers_;
};

}  // namespace doa
