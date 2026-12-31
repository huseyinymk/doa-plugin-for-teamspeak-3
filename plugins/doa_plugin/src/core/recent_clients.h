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
#include <QHash>
#include <QList>
#include <QString>

namespace doa {

struct RecentClient {
    QString nickname, uid, ip;
    quint64 dbId = 0;
    QDateTime leftAt;
};

// Clients that left a server since the plugin was loaded (newest first, 100 per server, one entry per UID),
// for "Ban from History".
class RecentClients {
  public:
    static RecentClients& instance()
    {
        static RecentClients r;
        return r;
    }
    void add(const QString& serverUid, const RecentClient& c);
    QList<RecentClient> list(const QString& serverUid) const { return byServer_.value(serverUid); }

  private:
    QHash<QString, QList<RecentClient>> byServer_;
};

}  // namespace doa
