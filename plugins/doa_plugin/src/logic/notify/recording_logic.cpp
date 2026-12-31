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
#include "logic/notify/recording_logic.h"

namespace doa {

RecChange recordingChange(bool was, bool now)
{
    if (was == now)
        return RecChange::None;
    return now ? RecChange::Started : RecChange::Stopped;
}

bool inScope(uint64 clientChannel, uint64 myChannel, bool wholeServer) { return wholeServer || (clientChannel != 0 && clientChannel == myChannel); }

RecMicStep recordingMicStep(bool option, int recordersInMyChannel, int seenBefore, bool held)
{
    RecMicStep s;
    if (!option || recordersInMyChannel <= 0) {
        s.release = held;
        return s;
    }
    s.seen = recordersInMyChannel;
    s.acquire = !held && recordersInMyChannel > seenBefore;  // fewer: nobody new records
    return s;
}

}  // namespace doa
