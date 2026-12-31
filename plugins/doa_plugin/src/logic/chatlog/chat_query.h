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

#include "logic/text_fold.h"

#include <QDate>
#include <QDateTime>
#include <QPair>
#include <QString>
#include <QVariantList>

#include <limits>

namespace doa {

// One logged chat line or poke.
struct ChatEntry {
    qint64 id = 0;  // database row (0 = not stored yet)
    QDateTime at;
    QString serverUid, serverName, channelName;
    QString kind;  // "server", "channel", "private", "poke"
    QString fromNick, fromUid, toNick, toUid, text;  // to…: of private messages and pokes
    bool mine = false;
};

// Chat Log window filters; empty fields do not filter. Dates are whole days (to = inclusive).
struct ChatQuery {
    QString serverUid, kind, channel, person, text;
    QDate from, to;
    bool oldestFirst = false;  // conversation view
};

// Text search matches anywhere in the text, also inside a word ("stanbul" finds "İstanbul'a").
// SQLite's FTS5 tokenizers only find word starts, so the index holds every three-letter piece (trigram) of each word
// instead: the document of a text is its distinct trigrams, separated by spaces, and a query asks for all trigrams of
// its words. A match is always confirmed by a literal (folded) LIKE. Words shorter than three letters are found by the
// LIKE alone.
QString trigramDocument(const QString& folded);
// FTS5 MATCH text for user text (already folded): every distinct trigram as a quoted term (all must be present);
// empty when no word has three letters or digits (no index narrowing then).
QString trigramQuery(const QString& folded);

// WHERE clause (without "WHERE"; empty = no filter) and its bind values in order. Text is always matched literally
// (folded LIKE). With `fts` the index (chat_tri) narrows the rows first; rows above `indexedTo` are not in the index
// yet and are checked by the LIKE alone.
QPair<QString, QVariantList> buildChatWhere(const ChatQuery& q, bool fts, qint64 indexedTo = std::numeric_limits<qint64>::max());

// Several of my tabs can see the same message. Which copy the Chat Logger writes:
struct ChatCopyFacts {
    int kind = 1;                  // ChatMessage::Kind: 0 poke, 1 private, 2 channel, 3 server
    bool mine = false;             // TeamSpeak's echo of my own message (only the tab that sent it gets one)
    bool fromMyOtherTab = false;   // sent by me in another of my tabs on this server
    bool primaryTab = true;        // this is my lowest tab on this server
    bool lowerTabInChannel = false;  // another of my tabs with a lower id is in this tab's channel
};
enum class ChatCopy { Skip, Log, LogAsMine };
ChatCopy chatCopy(const ChatCopyFacts& f);

}  // namespace doa
