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

#include <QDateTime>
#include <QList>
#include <QString>

#include <algorithm>
#include <optional>

namespace doa {

struct EventRow {
    quint64 serial = 0;  // set by EventRing::add
    QDateTime time;
    QString server, type, text;
    QString search;  // server and text folded (searchFold), for the window's filter
};

// The Event Log's rows: at most `limit`, the oldest are dropped.
class EventRing {
  public:
    // Appends; returns the serial of the row that was dropped to stay within the limit.
    std::optional<quint64> add(EventRow row)
    {
        row.serial = ++serial_;
        rows_.append(row);
        if (rows_.size() > limit_)
            return rows_.takeFirst().serial;
        return std::nullopt;
    }
    void setLimit(int limit)
    {
        limit_ = std::max(1, limit);
        while (rows_.size() > limit_)
            rows_.removeFirst();
    }
    int limit() const { return limit_; }
    void clear() { rows_.clear(); }
    const QList<EventRow>& rows() const { return rows_; }

  private:
    QList<EventRow> rows_;
    int limit_ = 2000;
    quint64 serial_ = 0;
};

}  // namespace doa
