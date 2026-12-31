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

#include "teamspeak/public_definitions.h"

#include <QList>
#include <QString>

#include <algorithm>

namespace doa {

// My open server tabs. Several tabs on the same server must not fight each other:
// a move made by any of my tabs counts as mine, and server-wide rules are enforced by one tab only.
class MyConnections {
  public:
    struct Tab {
        uint64 sch = 0;
        QString serverUid;
        anyID me = 0;
        QString myUid;
        bool connecting = false;  // it is me already, but it cannot act yet
    };

    MyConnections() = default;
    explicit MyConnections(QList<Tab> tabs) : tabs_(std::move(tabs)) {}

    // Tabs connected to the same server as `sch` (including sch), ascending.
    QList<uint64> sameServer(uint64 sch) const
    {
        const QString uid = serverOf(sch);
        QList<uint64> out;
        if (uid.isEmpty())
            return out;
        for (const Tab& t : tabs_)
            if (t.serverUid == uid && !t.connecting)
                out << t.sch;
        std::sort(out.begin(), out.end());
        return out;
    }

    // `client` (an id on the server of `sch`) is me in one of my tabs on that server.
    bool isMyClient(uint64 sch, anyID client) const
    {
        const QString uid = serverOf(sch);
        return client != 0 && !uid.isEmpty() &&
               std::any_of(tabs_.begin(), tabs_.end(), [&](const Tab& t) { return t.serverUid == uid && t.me == client; });
    }

    // `clientUid` is the identity of one of my tabs on that server.
    bool isMyIdentity(uint64 sch, const QString& clientUid) const
    {
        const QString uid = serverOf(sch);
        return !clientUid.isEmpty() && !uid.isEmpty() &&
               std::any_of(tabs_.begin(), tabs_.end(), [&](const Tab& t) { return t.serverUid == uid && t.myUid == clientUid; });
    }

    // The tab that enforces server-wide rules: the lowest tab id on that server.
    bool isPrimary(uint64 sch) const
    {
        const QList<uint64> same = sameServer(sch);
        return !same.isEmpty() && same.first() == sch;
    }

  private:
    QString serverOf(uint64 sch) const
    {
        for (const Tab& t : tabs_)
            if (t.sch == sch)
                return t.serverUid;
        return QString();
    }
    QList<Tab> tabs_;
};

}  // namespace doa
