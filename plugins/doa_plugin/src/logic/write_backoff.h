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

namespace doa {

// Writing a file that another program keeps locked: each failed try makes the next one wait longer (2 s, 4 s … 30 s),
// and only the first failure is worth a line in the log. Times: monotonic milliseconds (monoMs()).
class WriteBackoff {
  public:
    bool due(qint64 nowMs) const { return nowMs >= retryAt_; }

    // true: the first failure since the last success (log it)
    bool failed(qint64 nowMs)
    {
        const bool first = waitMs_ == 0;
        waitMs_ = first ? kFirstMs : std::min(waitMs_ * 2, kMaxMs);
        retryAt_ = nowMs + waitMs_;
        return first;
    }

    // true: it had failed before (log that it works again)
    bool succeeded()
    {
        const bool hadFailed = waitMs_ != 0;
        waitMs_ = retryAt_ = 0;
        return hadFailed;
    }

    static constexpr qint64 kFirstMs = 2000;
    static constexpr qint64 kMaxMs = 30000;

  private:
    qint64 waitMs_ = 0;
    qint64 retryAt_ = 0;
};

}  // namespace doa
