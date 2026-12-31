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

#include <optional>

namespace doa {

// What to do with a client that entered a guarded channel; nullopt = leave them alone.
inline std::optional<GuardAction> guardDecision(const GuardRule& rule, bool joinerIsMe, bool joinerIsQuery, bool movedInByMe, bool trusted)
{
    if (!rule.enabled || joinerIsMe || joinerIsQuery || movedInByMe)
        return std::nullopt;
    if (trusted && rule.exemptTrusted)
        return std::nullopt;
    return rule.action;
}

}  // namespace doa

namespace doa {

// Stay Away guards the channel I am in, except the server's default channel: everyone arrives there.
inline bool stayAwayGuards(uint64 myChannel, uint64 defaultChannel) { return myChannel != 0 && myChannel != defaultChannel; }

}  // namespace doa
