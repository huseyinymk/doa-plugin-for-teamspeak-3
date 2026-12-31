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

#include <QHash>
#include <QString>

namespace doa {

// Replaces {key} with vars[key] in one left-to-right pass (a filled-in value is never filled again: a nickname
// "{me}" stays as written); unknown placeholders stay as written.
inline QString fillPlaceholders(const QString& text, const QHash<QString, QString>& vars)
{
    QString out;
    out.reserve(text.size());
    int i = 0;
    while (i < text.size()) {
        const int open = text.indexOf(QLatin1Char('{'), i);
        const int close = open < 0 ? -1 : text.indexOf(QLatin1Char('}'), open + 1);
        if (close < 0) {
            out += text.midRef(i);
            break;
        }
        const auto key = text.mid(open + 1, close - open - 1);
        out += text.midRef(i, open - i);
        const auto it = vars.constFind(key);
        if (it != vars.cend()) {
            out += it.value();
            i = close + 1;
        } else {
            out += QLatin1Char('{');  // not a placeholder: keep it and look again right after the brace
            i = open + 1;
        }
    }
    return out;
}

}  // namespace doa
