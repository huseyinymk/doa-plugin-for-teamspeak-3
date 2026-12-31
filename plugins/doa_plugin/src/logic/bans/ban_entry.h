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

#include <QString>

namespace doa {

// One entry of a server's ban list (as TeamSpeak reports it).
struct BanEntry {
    uint64 id = 0;
    QString ip, name, uid;            // regular expressions for ip/name, exact UID
    QString mytsid;                   // myTeamSpeak ID (exact)
    uint64 created = 0, duration = 0;  // seconds since epoch; duration 0 = permanent
    uint64 invokerDbId = 0;
    QString reason, invokerName, lastNickname;
    int enforcements = 0;
};

}  // namespace doa
