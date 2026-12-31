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

namespace doa {

// Text of other people (names, metadata) for a place where TeamSpeak shows BBCode: a "[" that starts a tag gets an
// invisible space behind it, so the tag stays text. Other brackets ("[::1]:9987", "[Build: 1]") are left as they are.
inline QString withoutTags(QString text)
{
    static const QRegularExpression tag(QStringLiteral("\\[(?=\\s*/?\\s*(?:\\*|[A-Za-z][A-Za-z0-9]*(?![A-Za-z0-9:])))"));
    return text.replace(tag, QStringLiteral("[\u200B"));
}

}  // namespace doa
