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

#include "logic/mono_clock.h"
#include "teamspeak/public_definitions.h"

#include <QDateTime>
#include <QHash>
#include <QPair>

namespace doa {

// Remembers clients this plugin moved recently and where to, so protection modules do not fight our own moves
// (e.g. Stay Away must not throw out a client that Move Clients just brought in). Only a move into the same
// channel matches: a client we moved out who walks back in on their own is not our move.
class MoveTracker {
  public:
    static MoveTracker& instance()
    {
        static MoveTracker t;
        return t;
    }
    // Times: monotonic milliseconds (monoMs()); a move noted "in the future" (the clock went back) is not recent.
    void note(uint64 sch, anyID client, uint64 channel, qint64 nowMs = monoMs()) { last_[{sch, client}] = {channel, nowMs}; }
    bool recent(uint64 sch, anyID client, uint64 channel, qint64 windowMs = 5000, qint64 nowMs = monoMs()) const
    {
        const auto it = last_.find({sch, client});
        return it != last_.end() && it.value().first == channel && nowMs >= it.value().second && nowMs - it.value().second <= windowMs;
    }

    void forget(uint64 sch, anyID client, uint64 channel)
    {
        const auto it = last_.find({sch, client});
        if (it != last_.end() && it.value().first == channel)
            last_.erase(it);
    }

  private:
    QHash<QPair<uint64, anyID>, QPair<uint64, qint64>> last_;  // (tab, client) -> (channel, time)
};

}  // namespace doa
