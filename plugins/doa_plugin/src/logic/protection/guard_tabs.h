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

#include "logic/protection/configs.h"

#include <QList>

#include <algorithm>

namespace doa {

// Several of my tabs can sit in the same guarded channel (same server). Only one of them may move, kick, message or
// escalate (else every join is answered twice and the second move fails): the lowest tab id of `tabs`, my tabs on that
// server that the rule concerns.
inline bool enforcingTab(uint64 sch, QList<uint64> tabs)
{
    if (tabs.isEmpty())
        return false;
    std::sort(tabs.begin(), tabs.end());
    return tabs.first() == sch;
}

// Whether this tab applies `action`: a local mute belongs to each connection (every tab hears the channel), everything
// else happens once, from the enforcing tab.
inline bool guardActsHere(GuardAction action, bool enforcing) { return enforcing || action == GuardAction::MuteLocal; }

}  // namespace doa
