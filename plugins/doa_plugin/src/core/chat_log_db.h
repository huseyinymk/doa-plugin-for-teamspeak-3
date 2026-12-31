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

#include "core/sqlite_db.h"
#include "logic/chatlog/chat_query.h"
#include "logic/write_backoff.h"

#include <QList>
#include <QPair>
#include <QString>

namespace doa {

// Chat log (doa-plugin/chatlog.db). Entries are queued and written in one transaction (flush).
// Text search: a trigram index (chat_tri, FTS5, see trigramDocument) narrows the rows when this SQLite has FTS5; a
// literal (folded) LIKE always confirms. Every row up to `indexedTo` is in the index, no row above it: rows logged
// before the index existed are added a part at a time (indexStep), and until then the LIKE alone checks them.
// An index that fails (damaged) is off until the next start, which builds it again; the log goes on without it.
class ChatLogDb {
  public:
    bool open(const QString& path);
    void close();  // flushes first
    bool isOpen() const { return db_.isOpen(); }
    bool hasFts() const { return fts_; }

    void add(const ChatEntry& e);
    // Writes the queue in one transaction. A busy database or a failed commit keeps the queue for the next flush
    // (false then); a row the database refuses is dropped and logged.
    bool flush();
    // The same for timers (and before every read): after a failed write nothing is tried for a while (WriteBackoff).
    bool flushIfDue();
    int pending() const { return pending_.size(); }

    QList<ChatEntry> find(const ChatQuery& q, int limit, int offset);
    // The next `limit` entries after `after` (null = from the start) in the query's order: no OFFSET walk through a
    // big log (Load More, export). `ok`: false when the log could not be read to the end of them (damaged file, failing
    // disk; logged): fewer than `limit` entries then do not mean that there are no more.
    QList<ChatEntry> page(const ChatQuery& q, int limit, const ChatEntry* after = nullptr, bool* ok = nullptr);
    int count();
    QList<QPair<QString, QString>> servers();  // (uid, newest name) of every server in the log, by name

    // Index upkeep, a part at a time: returns how many rows (or steps) were done. 0: the index is complete, or (not
    // indexComplete()) another program is writing the database: to be called again later.
    int indexStep(int maxRows);
    bool indexComplete() const { return !fts_ || (!dropOldIndex_ && indexedTo_ >= maxId_); }

    // Pruning in parts. beginPrune decides what goes: entries older than maxDays (0 = no age limit) and all but the
    // newest maxRows (0 = no row limit; once over it, down to 99% of it, so the next prune is not due at once).
    // pruneStep deletes at most maxDelete of those, oldest first, and returns how many. 0: done, or (still pruning())
    // another program is writing the database: to be called again later.
    bool beginPrune(qint64 maxRows, int maxDays);
    int pruneStep(int maxDelete);
    bool pruning() const { return pruning_; }
    int prune(qint64 maxRows, int maxDays);  // everything at once; returns how many were deleted

    static constexpr int kMaxPending = 20000;  // messages queued while the database cannot be written

  private:
    bool addToUid();
    bool isCommon(const QString& text);
    QList<ChatEntry> select(const ChatQuery& q, int limit, int offset, const ChatEntry* after, bool useIndex, bool* ok = nullptr);
    bool openIndex();
    void indexFailed(const QString& why);
    bool markRebuild(QSqlError* error);

    SqliteDb db_{"chatlog"};
    QList<ChatEntry> pending_;
    bool toUid_ = false;  // the table has the column to_uid
    bool fts_ = false;
    bool indexOnDisk_ = false;    // chat_tri exists, also while it is not used (fts_ off)
    bool rebuildMarked_ = false;  // `meta` says that the next start builds it again
    bool dropOldIndex_ = false;   // the word index of earlier versions (chat_fts) is still there
    qint64 indexedTo_ = 0;        // every row up to this id is in chat_tri, no row above it
    qint64 maxId_ = 0;
    WriteBackoff backoff_;
    bool overflowLogged_ = false;
    bool pruning_ = false;
    qint64 pruneAt_ = 0, pruneId_ = -1;  // pruneStep deletes rows with (at, id) <= (pruneAt_, pruneId_)
};

}  // namespace doa
