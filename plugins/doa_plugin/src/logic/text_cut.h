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

#include <QRegularExpression>
#include <QString>

#include <algorithm>

namespace doa {

// The first `max` UTF-16 units of `s`, one less when that would cut an emoji (a surrogate pair) in half.
inline QString leftWhole(const QString& s, int max)
{
    int n = std::clamp(max, 0, static_cast<int>(s.size()));
    if (n > 0 && n < s.size() && s.at(n - 1).isHighSurrogate() && s.at(n).isLowSurrogate())
        --n;
    return s.left(n);
}

// `s` for one line of a table: line breaks and tabs become one space.
inline QString oneLine(QString s)
{
    static const QRegularExpression breaks(QStringLiteral("[\\t\\r\\n\\v\\f\\x{2028}\\x{2029}]+"));
    return s.replace(breaks, QStringLiteral(" "));
}

}  // namespace doa
