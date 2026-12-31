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

namespace doa {

enum class DurationUnit { Seconds, Minutes, Hours, Days };

// Seconds for banclient(); 0 means permanent.
// Only `permanent` gives 0: a bad amount or unit never turns into a permanent ban (amount at least 1, unknown unit
// counts as minutes).
inline uint64 banSeconds(int amount, DurationUnit unit, bool permanent)
{
    if (permanent)
        return 0;
    static constexpr uint64 mult[] = {1, 60, 3600, 86400};
    const int u = static_cast<int>(unit);
    return static_cast<uint64>(amount < 1 ? 1 : amount) * mult[u >= 0 && u < 4 ? u : 1];
}

}  // namespace doa
