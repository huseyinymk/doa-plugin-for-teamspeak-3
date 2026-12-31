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
#include "logic/clients/find_client.h"

#include "logic/text_fold.h"

#include <QHash>
#include <QSet>

namespace doa {

QList<FoundClient> findClients(const QString& text, const QList<FoundClient>& online, const QList<FoundClient>& seen)
{
    QList<FoundClient> out;
    const QString t = text.trimmed();
    if (t.isEmpty())
        return out;
    const QString f = searchFold(t);
    const auto matches = [&](const FoundClient& c) { return searchFold(c.nickname).contains(f) || c.uid.startsWith(t); };
    QSet<QString> onlineUids, knownAs;  // everyone online; those of them an earlier nickname matches
    for (const FoundClient& c : online)
        onlineUids.insert(c.uid);
    for (const FoundClient& c : seen)
        if (onlineUids.contains(c.uid) && matches(c))
            knownAs.insert(c.uid);
    for (const FoundClient& c : online)
        if (matches(c) || knownAs.contains(c.uid))
            out.append(c);  // under the name they have now
    QHash<QString, int> offline;  // uid -> index in out
    for (const FoundClient& c : seen) {
        if (onlineUids.contains(c.uid) || !matches(c))
            continue;
        const auto it = offline.constFind(c.uid);
        if (it == offline.cend()) {
            offline.insert(c.uid, out.size());
            out.append(c);
        } else if (out.at(*it).lastSeen < c.lastSeen) {
            out[*it] = c;
        }
    }
    return out;
}

}  // namespace doa
