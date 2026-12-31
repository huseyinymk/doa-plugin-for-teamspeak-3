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

#include <QDateTime>
#include <QJsonArray>
#include <QList>
#include <QString>

namespace doa {

struct HistoryEntry {
    QString key;  // server UID, else "host:port"
    QString serverName, typedHost, resolvedIp, nickname;
    quint16 typedPort = 9987, resolvedPort = 0;
    int count = 0;
    QDateTime first, last;
};

// Server UID when known, else "host:port".
QString historyKey(const QString& serverUid, const QString& host, quint16 port);

// Connection History: one entry per server, newest connection first.
class HistoryStore {
  public:
    // A connection was established: adds the entry or merges it (count + 1, keeps first, updates the rest;
    // a known resolved IP is kept unless `seen` brings one).
    void recordConnect(const HistoryEntry& seen);
    // `typedHost`/`typedPort`: the address that was looked up. Ignored when the entry has another one by now (a slow
    // lookup, and I connected to the same server by another address meanwhile).
    void setResolved(const QString& key, const QString& typedHost, quint16 typedPort, const QString& ip, quint16 port);
    void remove(const QString& key);
    QList<HistoryEntry> entries() const { return entries_; }

    QJsonArray toJson() const;
    static HistoryStore fromJson(const QJsonArray& a);

  private:
    QList<HistoryEntry> entries_;
};

}  // namespace doa
