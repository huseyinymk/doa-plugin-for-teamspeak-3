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
#include "logic/write_backoff.h"

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace doa {

// A client seen with a nickname on a server.
struct NickSighting {
    QString uid, nickname, serverUid, serverName;
    QDateTime at;
};

// One nickname of a client (per server) with the first and last time it was seen.
struct NickRow {
    QString nickname, serverName;
    QDateTime first, last;
};

struct SeenClient {
    QString uid, nickname, serverName;
    QDateTime lastSeen;
};

struct ClientNote {
    QString note;
    QStringList tags;
};

// Local client database (doa-plugin/clients.db): nicknames per UID with first/last seen, notes and tags per UID.
// Sightings are queued and written in one transaction (flush) — a large server must not cause one write per client.
// The queue keeps one entry per (UID, nickname, server), however often a client is seen before the next flush.
class ClientDb {
  public:
    bool open(const QString& path);
    void close();  // flushes first
    bool isOpen() const { return db_.isOpen(); }

    void record(const NickSighting& s);
    // Writes the queue in one transaction. Nothing is lost when the database is busy or the commit fails: the queue
    // is kept for the next flush. Returns false then.
    bool flush();
    // The same for timers (and before every read): after a failed write nothing is tried for a while (WriteBackoff).
    bool flushIfDue();
    int pending() const { return pending_.size(); }

    QList<NickRow> history(const QString& uid);  // newest first
    std::optional<NickRow> lastSeen(const QString& uid);
    QString note(const QString& uid);
    QStringList tags(const QString& uid);
    // One query (the info panel asks for both). `ok`: for a caller that writes them back: false when they could not be
    // read (an empty note is none then), and a database another program holds is waited for.
    ClientNote noteAndTags(const QString& uid, bool* ok = nullptr);
    bool setNote(const QString& uid, const QString& note, const QStringList& tags);  // both empty = delete
    // Case-insensitive (Turkish aware) part of a nickname, or the start of a UID (case-sensitive); one row per UID,
    // most recently seen first.
    QList<SeenClient> search(const QString& text, int limit);

    // Retention: a client's whole nickname history goes when the client was last seen before `cutoff`; a client
    // with a note or tags is kept forever. pruneStep checks at most `maxClients` clients after `*cursor` (a UID; empty
    // = from the start), advances the cursor and adds the deleted rows to `*deleted`; false once every client was
    // checked. prune() runs it to the end.
    bool pruneStep(const QDateTime& cutoff, QString* cursor, int maxClients, int* deleted);
    int prune(const QDateTime& cutoff);
    static constexpr int kRetentionDays = 730;  // two years
    static constexpr int kMaxPending = 50000;   // distinct sightings queued while the database cannot be written

  private:
    struct Pending {
        NickSighting s;
        QDateTime first, last;
    };
    SqliteDb db_{"clients"};
    QHash<QString, Pending> pending_;  // key: uid, nickname, server uid
    WriteBackoff backoff_;
    bool overflowLogged_ = false;
};

}  // namespace doa
