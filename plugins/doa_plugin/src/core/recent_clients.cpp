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
#include "core/recent_clients.h"

namespace doa {

void RecentClients::add(const QString& serverUid, const RecentClient& c)
{
    QList<RecentClient>& list = byServer_[serverUid];
    for (int i = list.size() - 1; i >= 0; --i)
        if (!c.uid.isEmpty() && list.at(i).uid == c.uid)
            list.removeAt(i);
    list.prepend(c);
    while (list.size() > 100)
        list.removeLast();
}

}  // namespace doa
