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

#include <QElapsedTimer>

namespace doa {

// Milliseconds on the monotonic clock (since the PC started, plus a year). Every duration, interval, rate limit and
// idle check uses it: unlike the wall clock it never jumps when the time is set by hand, synchronised or the time
// zone changes. The year makes "0 = never" safe for any window even right after boot (now - 0 is always more than a
// window). Not a date: never store it or show it.
inline qint64 monoMs()
{
    constexpr qint64 kYearMs = 365LL * 24 * 3600 * 1000;
    QElapsedTimer t;
    t.start();
    return t.msecsSinceReference() + kYearMs;
}

}  // namespace doa
