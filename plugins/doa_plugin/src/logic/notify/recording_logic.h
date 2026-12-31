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

enum class RecChange { None, Started, Stopped };
RecChange recordingChange(bool was, bool now);

// A recorder in `clientChannel` concerns me: in my channel, or anywhere with the whole-server scope.
bool inScope(uint64 clientChannel, uint64 myChannel, bool wholeServer);

// "Mute my microphone while someone in my channel records", for one tab. `seenBefore`: the recorder count of the last
// check, `held`: Recording Alert holds the microphone now. A new recorder (or the first one) takes the microphone;
// after a manual unmute only another recorder does that again, never one who stops. While the option is off nothing is
// remembered (seen 0), so switching it on while someone records mutes at once. In another channel the count starts at
// 0 (the recorders there are others).
struct RecMicStep {
    bool acquire = false, release = false;
    int seen = 0;  // remember for the next check
};
RecMicStep recordingMicStep(bool option, int recordersInMyChannel, int seenBefore, bool held);

}  // namespace doa
