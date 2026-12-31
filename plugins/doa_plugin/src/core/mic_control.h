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

#include "logic/away/mic_arbiter.h"
#include "teamspeak/public_definitions.h"

namespace doa {

// The microphone arbiter of a server tab (Away and Recording Alert share it, see MicArbiter). It survives a
// disconnect (an auto-reconnect keeps the same tab).
MicArbiter& micArbiter(uint64 sch);
// Plugin shutdown: every tab's arbiter lets go (a microphone DOA muted is unmuted).
void releaseAllMicArbiters();

}  // namespace doa
