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

#include <QString>

namespace doa {

// Case-insensitive form for searching and comparing names: Unicode NFC first (a decomposed "é", e + U+0301, is "é"),
// then case folding; Turkish dotted/dotless i match too: İ, I, ı and i all become i (and the dot of a decomposed or
// lowered İ, i + U+0307, goes with it; other dots, like ż, stay).
QString searchFold(const QString& s);

// Folds are stored beside the text in the chat log and the client database. Bumped whenever searchFold changes:
// rows folded by an older version are folded again once (core/stored_folds).
// 1 = case + Turkish i (older databases), 2 = NFC first, only the dot of İ dropped.
constexpr int kSearchFoldVersion = 2;

// SQL LIKE pattern "contains `text`" with \ % _ escaped (use with ESCAPE '\').
QString likeContains(const QString& text);

}  // namespace doa
