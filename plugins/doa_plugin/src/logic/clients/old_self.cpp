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
#include "logic/clients/old_self.h"

#include <algorithm>

namespace doa {

QList<anyID> oldSelves(const QList<ClientInfo>& clients, const QString& myUid, const QList<anyID>& myTabs)
{
    QList<anyID> out;
    if (myUid.isEmpty())
        return out;
    for (const ClientInfo& c : clients)
        if (c.uid == myUid && !c.isQuery && !myTabs.contains(c.id))
            out << c.id;
    return out;
}

QList<anyID> confirmedGhosts(const QList<QPair<anyID, QString>>& before, const QList<ClientInfo>& now, const QString& myUid, const QList<anyID>& myTabs)
{
    QList<anyID> out;
    const QList<anyID> current = oldSelves(now, myUid, myTabs);
    for (const ClientInfo& c : now)
        if (current.contains(c.id) && before.contains(qMakePair(c.id, c.nickname)))
            out << c.id;
    return out;
}

QString restoredNickname(const QString& current, const QString& wanted)
{
    if (wanted.isEmpty() || current == wanted || !current.startsWith(wanted))
        return QString();
    const QString rest = current.mid(wanted.size());
    return std::all_of(rest.begin(), rest.end(), [](QChar c) { return c.isDigit(); }) ? wanted : QString();
}

}  // namespace doa
