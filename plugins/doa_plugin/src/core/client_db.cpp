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
#include "core/client_db.h"

#include "core/logger.h"
#include "core/stored_folds.h"
#include "logic/mono_clock.h"
#include "logic/text_fold.h"

#include <QSqlQuery>
#include <QVariant>

#include <algorithm>

namespace doa {

namespace {
QDateTime fromMs(const QVariant& v) { return QDateTime::fromMSecsSinceEpoch(v.toLongLong()); }
QString tag() { return QStringLiteral("clientdb"); }
QString pendingKey(const NickSighting& s) { return s.uid + QLatin1Char('\n') + s.nickname + QLatin1Char('\n') + s.serverUid; }
}  // namespace

bool ClientDb::open(const QString& path)
{
    if (!db_.open(path))
        return false;
    db_.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS nicks(uid TEXT NOT NULL, nickname TEXT NOT NULL, name_fold TEXT NOT NULL, server_uid TEXT NOT NULL, "
                            "server_name TEXT, first_seen INTEGER NOT NULL, last_seen INTEGER NOT NULL, PRIMARY KEY(uid, nickname, server_uid))"));
    db_.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS nicks_last ON nicks(uid, last_seen)"));
    db_.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS notes(uid TEXT PRIMARY KEY, note TEXT, tags TEXT, updated INTEGER)"));
    prepareMeta(db_.db());
    refoldStoredText(db_.db(), QStringLiteral("nicks"), {{QStringLiteral("nickname"), QStringLiteral("name_fold")}});  // once per database
    db_.setBusyTimeout(SqliteDb::kBriefMs);  // from here on timers and searches use it
    return true;
}

void ClientDb::close()
{
    if (db_.isOpen())
        db_.setBusyTimeout(SqliteDb::kPatientMs);  // the last chance to write
    if (!flush() && !pending_.isEmpty())
        logWarning(tag(), QStringLiteral("%1 sightings could not be written at close").arg(pending_.size()));
    pending_.clear();
    backoff_ = WriteBackoff();
    db_.close();
}

void ClientDb::record(const NickSighting& s)
{
    if (s.uid.isEmpty() || s.nickname.isEmpty())
        return;
    const QString key = pendingKey(s);
    auto it = pending_.find(key);
    if (it != pending_.end()) {
        it->first = std::min(it->first, s.at);
        it->last = std::max(it->last, s.at);
        it->s.serverName = s.serverName;
        return;
    }
    if (pending_.size() >= kMaxPending) {  // the database has not been writable for a long time
        if (!overflowLogged_)
            logWarning(tag(), QStringLiteral("The client database cannot be written; new sightings are dropped"));
        overflowLogged_ = true;
        return;
    }
    pending_.insert(key, {s, s.at, s.at});
}

bool ClientDb::flushIfDue() { return backoff_.due(monoMs()) && flush(); }

bool ClientDb::flush()
{
    if (pending_.isEmpty())
        return true;
    if (!db_.isOpen())
        return false;
    const QSqlDatabase d = db_.db();
    SqliteTransaction t(d);
    bool ok = t.active();  // false: the database could not take the rows now, everything is kept for the next flush
    QSqlError error = t.error();
    if (ok) {
        QSqlQuery q(d);
        q.prepare(QStringLiteral("INSERT INTO nicks(uid, nickname, name_fold, server_uid, server_name, first_seen, last_seen) VALUES(?, ?, ?, ?, ?, ?, ?) "
                                 "ON CONFLICT(uid, nickname, server_uid) DO UPDATE SET first_seen = min(first_seen, excluded.first_seen), "
                                 "last_seen = max(last_seen, excluded.last_seen), server_name = excluded.server_name"));
        for (const Pending& p : std::as_const(pending_)) {
            q.addBindValue(p.s.uid);
            q.addBindValue(p.s.nickname);
            q.addBindValue(searchFold(p.s.nickname));
            q.addBindValue(p.s.serverUid.isNull() ? QString::fromLatin1("") : p.s.serverUid);  // NOT NULL column
            q.addBindValue(p.s.serverName);
            q.addBindValue(p.first.toMSecsSinceEpoch());
            q.addBindValue(p.last.toMSecsSinceEpoch());
            if (q.exec())
                continue;
            if (SqliteDb::isTransientError(q.lastError().nativeErrorCode())) {
                error = q.lastError();
                ok = false;
                break;
            }
            // this row can never be written (it would block every later flush): it is dropped
            logWarning(tag(), QStringLiteral("Dropped a sighting of %1: %2").arg(p.s.uid, q.lastError().text()));
        }
    }
    if (ok && !t.commit()) {
        error = t.error();
        ok = false;
    }
    if (!ok) {
        if (backoff_.failed(monoMs()))  // once, not at every try
            logWarning(tag(), QStringLiteral("The client database cannot be written now (%1); the sightings are kept and written later").arg(error.text()));
        return false;
    }
    if (backoff_.succeeded())
        logInfo(tag(), QStringLiteral("The client database can be written again; %1 sightings written").arg(pending_.size()));
    pending_.clear();
    overflowLogged_ = false;
    return true;
}

QList<NickRow> ClientDb::history(const QString& uid)
{
    flushIfDue();
    QList<NickRow> out;
    if (!db_.isOpen())
        return out;
    QSqlQuery q(db_.db());
    q.setForwardOnly(true);  // read once, in order: the driver need not keep every row
    q.prepare(QStringLiteral("SELECT nickname, server_name, first_seen, last_seen FROM nicks WHERE uid = ? ORDER BY last_seen DESC"));
    q.addBindValue(uid);
    if (q.exec())
        while (q.next())
            out.append({q.value(0).toString(), q.value(1).toString(), fromMs(q.value(2)), fromMs(q.value(3))});
    return out;
}

std::optional<NickRow> ClientDb::lastSeen(const QString& uid)
{
    flushIfDue();
    if (!db_.isOpen())
        return std::nullopt;
    QSqlQuery q(db_.db());
    q.prepare(QStringLiteral("SELECT nickname, server_name, first_seen, last_seen FROM nicks WHERE uid = ? ORDER BY last_seen DESC LIMIT 1"));
    q.addBindValue(uid);
    if (!q.exec() || !q.next())
        return std::nullopt;
    return NickRow{q.value(0).toString(), q.value(1).toString(), fromMs(q.value(2)), fromMs(q.value(3))};
}

QString ClientDb::note(const QString& uid) { return noteAndTags(uid).note; }

QStringList ClientDb::tags(const QString& uid) { return noteAndTags(uid).tags; }

ClientNote ClientDb::noteAndTags(const QString& uid, bool* ok)
{
    ClientNote n;
    if (ok)
        *ok = false;
    if (!db_.isOpen())
        return n;
    QSqlQuery q(db_.db());
    q.prepare(QStringLiteral("SELECT note, tags FROM notes WHERE uid = ?"));
    q.addBindValue(uid);
    if (ok)
        db_.setBusyTimeout(SqliteDb::kPatientMs);
    const bool read = q.exec() && (q.next() || !q.lastError().isValid());
    if (ok) {
        db_.setBusyTimeout(SqliteDb::kBriefMs);
        *ok = read;
        if (!read)
            logWarning(tag(), QStringLiteral("Could not read the note of %1: %2").arg(uid, q.lastError().text()));
    }
    if (q.isValid()) {
        n.note = q.value(0).toString();
        n.tags = q.value(1).toString().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }
    return n;
}

bool ClientDb::setNote(const QString& uid, const QString& note, const QStringList& tags)
{
    if (!db_.isOpen() || uid.isEmpty())
        return false;
    QStringList clean;
    for (const QString& t : tags) {
        const QString s = t.trimmed();
        if (!s.isEmpty() && !clean.contains(s))
            clean << s;
    }
    QSqlQuery q(db_.db());
    if (note.trimmed().isEmpty() && clean.isEmpty()) {
        q.prepare(QStringLiteral("DELETE FROM notes WHERE uid = ?"));
        q.addBindValue(uid);
    } else {
        q.prepare(QStringLiteral("INSERT OR REPLACE INTO notes(uid, note, tags, updated) VALUES(?, ?, ?, ?)"));
        q.addBindValue(uid);
        q.addBindValue(note);
        q.addBindValue(clean.join(QLatin1Char('\n')));
        q.addBindValue(QDateTime::currentMSecsSinceEpoch());
    }
    db_.setBusyTimeout(SqliteDb::kPatientMs);  // the user is waiting for it
    const bool saved = q.exec();
    db_.setBusyTimeout(SqliteDb::kBriefMs);
    if (!saved)
        logWarning(tag(), QStringLiteral("Could not save the note of %1: %2").arg(uid, q.lastError().text()));
    return saved;
}

QList<SeenClient> ClientDb::search(const QString& text, int limit)
{
    flushIfDue();
    QList<SeenClient> out;
    const QString t = text.trimmed();
    if (t.isEmpty() || !db_.isOpen() || limit <= 0)
        return out;
    QSqlQuery q(db_.db());
    q.setForwardOnly(true);
    // one row per client: with MAX(last_seen) SQLite takes the other columns from the newest matching row. Every name is
    // read anyway, so in the table's order (by the UID index it takes four times as long). When the client was last seen
    // comes from all of their names.
    q.prepare(QStringLiteral("SELECT uid, nickname, server_name, (SELECT MAX(last_seen) FROM nicks n WHERE n.uid = m.uid) FROM "
                             "(SELECT uid, nickname, server_name, MAX(last_seen) FROM nicks NOT INDEXED WHERE name_fold LIKE ? ESCAPE '\\' OR substr(uid, 1, ?) = ? "
                             "GROUP BY uid) m ORDER BY 4 DESC LIMIT ?"));
    q.addBindValue(likeContains(searchFold(t)));
    q.addBindValue(t.size());
    q.addBindValue(t);
    q.addBindValue(limit);
    if (q.exec())
        while (q.next())
            out.append({q.value(0).toString(), q.value(1).toString(), q.value(2).toString(), fromMs(q.value(3))});
    return out;
}

bool ClientDb::pruneStep(const QDateTime& cutoff, QString* cursor, int maxClients, int* deleted)
{
    flushIfDue();
    if (!db_.isOpen() || maxClients <= 0)
        return false;
    QStringList old;
    int clients = 0;
    {
        // one row per client, in UID order (the uid/last_seen index serves both the grouping and the order)
        QSqlQuery q(db_.db());
        q.prepare(QStringLiteral("SELECT uid, MAX(last_seen) FROM nicks WHERE uid > ? GROUP BY uid ORDER BY uid LIMIT ?"));
        q.addBindValue(cursor->isNull() ? QString::fromLatin1("") : *cursor);
        q.addBindValue(maxClients);
        if (!q.exec())
            return false;
        const qint64 cutoffMs = cutoff.toMSecsSinceEpoch();
        while (q.next()) {
            ++clients;
            *cursor = q.value(0).toString();
            if (q.value(1).toLongLong() < cutoffMs)
                old << *cursor;
        }
    }
    if (!old.isEmpty()) {
        const QSqlDatabase d = db_.db();
        SqliteTransaction t(d);
        if (!t.active())
            return false;  // another program is writing: tried again at the next prune
        int n = 0;
        QSqlError error;
        bool ok = true;
        {
            QSqlQuery del(d);
            del.prepare(QStringLiteral("DELETE FROM nicks WHERE uid = ? AND NOT EXISTS (SELECT 1 FROM notes WHERE notes.uid = nicks.uid)"));
            for (const QString& uid : std::as_const(old)) {
                del.addBindValue(uid);
                if (!del.exec()) {
                    error = del.lastError();
                    ok = false;
                    break;
                }
                n += del.numRowsAffected();
            }
        }
        if (!ok || !t.commit()) {
            logWarning(tag(), QStringLiteral("Pruning failed: %1").arg((ok ? t.error() : error).text()));
            return false;
        }
        if (deleted)
            *deleted += n;
    }
    return clients == maxClients;
}

int ClientDb::prune(const QDateTime& cutoff)
{
    QString cursor;
    int deleted = 0;
    while (pruneStep(cutoff, &cursor, 1000, &deleted)) {
    }
    return deleted;
}

}  // namespace doa
