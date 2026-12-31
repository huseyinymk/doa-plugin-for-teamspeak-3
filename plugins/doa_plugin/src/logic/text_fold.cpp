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
#include "logic/text_fold.h"

namespace doa {

QString searchFold(const QString& s)
{
    // NFC before folding: case folding maps one code point at a time (ASCII text is returned as it is, fast)
    const QString f = s.normalized(QString::NormalizationForm_C).toCaseFolded();
    QString out;
    out.reserve(f.size());
    for (const QChar c : f) {
        if (c.unicode() == 0x0130 || c.unicode() == 0x0131)  // İ (no simple case fold) and ı
            out.append(QLatin1Char('i'));
        else if (c.unicode() == 0x0307 && out.endsWith(QLatin1Char('i')))  // i + combining dot above: a lowered İ
            continue;
        else
            out.append(c);
    }
    return out;
}

QString likeContains(const QString& text)
{
    QString e;
    e.reserve(text.size() + 4);
    for (const QChar c : text) {
        if (c == QLatin1Char('\\') || c == QLatin1Char('%') || c == QLatin1Char('_'))
            e.append(QLatin1Char('\\'));
        e.append(c);
    }
    return QLatin1Char('%') + e + QLatin1Char('%');
}

}  // namespace doa
