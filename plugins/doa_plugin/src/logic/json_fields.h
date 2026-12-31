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

#include <QDateTime>
#include <QJsonValue>
#include <QString>
#include <cmath>

namespace doa {

// Values in DOA's files (settings, channel backups, history), which may be hand-edited or restored from elsewhere.

// Times are written in UTC with milliseconds ("2026-11-24T07:00:00.250Z"): the same instant whatever the time zone or
// daylight saving time. Read back as local time, so everything shows local time as before. Older files
// hold local time without an offset; those are read as local time. Invalid or empty: an invalid QDateTime.
inline QString timeToJson(const QDateTime& t) { return t.isValid() ? t.toUTC().toString(Qt::ISODateWithMs) : QString(); }
inline QDateTime timeFromJson(const QJsonValue& v)
{
    const QDateTime t = QDateTime::fromString(v.toString(), Qt::ISODate);
    return t.isValid() ? t.toLocalTime() : QDateTime();
}

// A channel, group or database id: a string (exact for all 64 bits) or a number. Anything else (negative, fractional,
// too large, not a number) is 0 = none; converting a negative double straight to uint64 is undefined behaviour.
inline uint64 jsonId(const QJsonValue& v)
{
    if (v.isString()) {
        const QString s = v.toString().trimmed();
        bool ok = false;
        const uint64 id = s.startsWith(QLatin1Char('-')) ? 0 : s.toULongLong(&ok);
        return ok ? id : 0;
    }
    if (!v.isDouble())
        return 0;
    const double d = v.toDouble();
    if (!(d >= 0) || d >= 18446744073709551616.0 || std::floor(d) != d)
        return 0;
    return static_cast<uint64>(d);
}

}  // namespace doa
