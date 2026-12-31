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

#include <QHash>
#include <QPair>
#include <iterator>

namespace doa {

// Modules keep their own tables of requests waiting for the server's answer: return code -> (tab, what was asked).
// A request that was not sent (local error) and a tab that lost its connection never get an answer, so their entries
// are dropped: the first with `table.remove(rc)` at the call, the second with forgetTab() on disconnect.
template <class K, class V> void forgetTab(QHash<K, QPair<uint64, V>>& table, uint64 sch)
{
    for (auto it = table.begin(); it != table.end();)
        it = it.value().first == sch ? table.erase(it) : std::next(it);
}

}  // namespace doa
