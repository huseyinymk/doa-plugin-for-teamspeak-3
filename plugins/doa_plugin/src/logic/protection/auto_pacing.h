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

#include <QtGlobal>

#include <algorithm>
#include <limits>

namespace doa {

// Pacing of the automatic protection commands of one server tab (moves, kicks, notices).
// Base gap = the Flood Protection interval (0 = off: send at once). A flood error from the server slows every later
// command down (1 s, 2 s, 4 s, at most 5 s), once per burst of answers; a minute without flood errors goes back to the base.
class AutoPacing {
  public:
    void setBaseGapMs(int ms)
    {
        base_ = std::max(0, ms);
        if (gap_ < base_ || lastFlood_ == kNever)
            gap_ = base_;
    }
    int gapMs() const { return gap_; }

    // How long the next command has to wait.
    qint64 delayMs(qint64 nowMs) const
    {
        if (lastSend_ == kNever)
            return 0;
        return std::max<qint64>(0, lastSend_ + gap_ - nowMs);
    }
    void sent(qint64 nowMs) { lastSend_ = nowMs; }

    // A command was refused for flooding; returns the (new) gap, which is also the wait before it is sent again.
    int flooded(qint64 nowMs)
    {
        if (lastFlood_ == kNever || nowMs - lastFlood_ >= gap_)
            gap_ = std::min(std::max({gap_ * 2, kFirstFloodGapMs, base_}), std::max(kMaxGapMs, base_));
        lastFlood_ = nowMs;
        return gap_;
    }

    // Called now and then (each send): long enough without flood errors, back to the configured gap.
    void calm(qint64 nowMs)
    {
        if (lastFlood_ != kNever && nowMs - lastFlood_ >= kCalmMs) {
            gap_ = base_;
            lastFlood_ = kNever;
        }
    }

  private:
    static constexpr qint64 kNever = std::numeric_limits<qint64>::min();
    static constexpr int kFirstFloodGapMs = 1000;
    static constexpr int kMaxGapMs = 5000;
    static constexpr qint64 kCalmMs = 60000;
    int base_ = 0, gap_ = 0;
    qint64 lastSend_ = kNever, lastFlood_ = kNever;
};

}  // namespace doa
