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
#include "logic/text_split.h"

#include <QTextBoundaryFinder>

namespace doa {
namespace {
int utf8Len(const QString& s, int i)  // UTF-8 length of the code point starting at s[i]; surrogate pair = 4
{
    const QChar c = s.at(i);
    if (c.isHighSurrogate() && i + 1 < s.size() && s.at(i + 1).isLowSurrogate())
        return 4;
    const ushort u = c.unicode();
    return u < 0x80 ? 1 : (u < 0x800 ? 2 : 3);
}
int charWidth(const QString& s, int i) { return utf8Len(s, i) == 4 ? 2 : 1; }  // QChars used

// The last place at or before `end` (inside the text) between two characters as the reader sees them; 0 = none.
int characterStart(const QString& text, int end)
{
    const QString s = text.left(end + 2);  // what follows the code point at `end` does not matter
    const QChar joiner(0x200D);            // joins emoji to one; the finder breaks after it
    QTextBoundaryFinder f(QTextBoundaryFinder::Grapheme, s);
    f.setPosition(end);
    if (!f.isAtBoundary())
        f.toPreviousBoundary();
    while (f.position() > 0 && (s.at(f.position() - 1) == joiner || s.at(f.position()) == joiner))
        f.toPreviousBoundary();
    return qMax(0, f.position());
}

void addPart(QStringList& parts, const QString& part)
{
    if (!part.trimmed().isEmpty())
        parts << part;
}
}  // namespace

QStringList splitMessage(const QString& text, int maxUtf8Bytes)
{
    QStringList parts;
    QString rest = text;
    while (!rest.isEmpty()) {
        int bytes = 0, end = 0;  // end = QChar count of the longest prefix that fits
        while (end < rest.size()) {
            const int len = utf8Len(rest, end);
            if (bytes + len > maxUtf8Bytes)
                break;
            bytes += len;
            end += charWidth(rest, end);
        }
        if (end >= rest.size()) {
            addPart(parts, rest);
            break;
        }
        if (end == 0)  // single character larger than the limit: take it anyway
            end = charWidth(rest, 0);
        int cut = rest.lastIndexOf(QLatin1Char('\n'), end);
        if (cut <= 0 || cut > end)
            cut = rest.lastIndexOf(QLatin1Char(' '), end);
        if (cut > 0 && cut <= end) {
            addPart(parts, rest.left(cut));
            rest = rest.mid(cut + 1);
        } else {
            if (const int whole = end < rest.size() ? characterStart(rest, end) : 0)
                end = whole;
            addPart(parts, rest.left(end));
            rest = rest.mid(end);
        }
    }
    return parts;
}

}  // namespace doa
