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
#include "logic/history/history_store.h"

#include <QHostInfo>

#include <functional>

namespace doa {

// Tools > Connection History…: every server I connected to, with the address as typed and its resolved IP.
// Stored in <data>/connection_history.json (never written when it could not be read).
class ConnectionHistoryModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("connection_history"); }
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void shutdown() override;

    static const HistoryStore& store();
    // Changes the list and writes it. `fn` may run again later (on a list that a second process wrote): it captures by value.
    static void change(const std::function<void(HistoryStore&)>& fn);
    static void remove(const QString& key);

    // The address `typed` (as it was connected to) is `ip`:`port`.
    static void resolved(const HistoryEntry& typed, const QString& ip, quint16 port);

  private:
    static HistoryStore& newest(bool tryAgain);
};

// Finds the IP and port of a server address the way TeamSpeak does (the order is in the readme of its TSDNS server:
// "#1 _ts3 SRV record, #2 _tsdns SRV record, #3 DNS"; since client 3.1 TSDNS is asked only where a _tsdns._tcp SRV record
// of the registered domain points to). `found` runs once, or never when nothing answered; the object deletes itself.
// The host lookup reports through a string-based slot: Qt then keeps no code object of this DLL for it, and the object
// (a child of runtimeParent()) is gone at shutdown, so a lookup still running when the plugin unloads calls nothing of ours.
class AddressLookup : public QObject {
    Q_OBJECT
  public:
    using Found = std::function<void(const QString& ip, quint16 port)>;
    AddressLookup(QString host, quint16 port, Found found, QObject* parent);
    void start();
    void askTsdns(const QString& server, quint16 serverPort);  // (the second step, also called by tests)

  public slots:
    void hostFound(const QHostInfo& info);

  private:
    void tsdns();
    void dns();
    void lookupHost(const QString& name, quint16 port);
    void finish(const QString& ip, quint16 port);

    QString host_;
    quint16 port_;
    Found found_;
    quint16 lookupPort_ = 0;  // belongs to the name being looked up
    bool last_ = false;       // the plain DNS lookup: nothing comes after it
};

}  // namespace doa
