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

#include "logic/chatlog/chat_query.h"

#include <QList>
#include <QString>

namespace doa {

// The shown name of ChatEntry::kind ("server", "channel", "private", "poke") in the chosen language.
QString chatKindName(const QString& kind);
// ChatEntry::text begins with this when Spam Blocker hid the message; chatText() gives the text to show.
extern const QString kBlockedPrefix;
QString chatText(const QString& stored);

// "2026-11-24 12:00:00 [Server] [kind] [channel] From -> To: text", one line per entry (text newlines kept indented).
// Lines of consecutive parts can simply be appended (a big export is written part by part).
QString exportText(const QList<ChatEntry>& entries);
// A standalone HTML page with one table row per entry (all text HTML-escaped) = header + rows + footer; a big export
// writes the header, then the rows part by part, then the footer.
QString exportHtml(const QList<ChatEntry>& entries);
QString exportHtmlHeader();
QString exportHtmlRows(const QList<ChatEntry>& entries);
QString exportHtmlFooter();

}  // namespace doa
