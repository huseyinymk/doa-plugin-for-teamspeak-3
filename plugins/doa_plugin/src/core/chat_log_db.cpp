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
#include "core/chat_log_db.h"

#include "core/logger.h"
#include "core/stored_folds.h"
#include "logic/mono_clock.h"

#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>

namespace doa {

namespace {
QString tag() { return QStringLiteral("chat_logger"); }
QString kIndexedTo() { return QStringLiteral("tri_indexed_to"); }
QString kRebuild() { return QStringLiteral("tri_rebuild"); }
QString kVersion() { return QStringLiteral("tri_version"); }
// A contentless index forgets a row only when told the exact document it was given (pruning recomputes it with
// trigramDocument): any change to trigramDocument must raise this number, which rebuilds the index once.
constexpr qint64 kIndexVersion = 1;

// A statement of the index, or the commit that writes its pages, failed: is the index itself broken? Otherwise the
// database as a whole cannot be written now (busy, disk full) and the same is tried again later.
bool isDamage(const QSqlError& e) { return (e.nativeErrorCode().toInt() & 0xFF) == 11; }  // SQLITE_CORRUPT, also of a virtual table
bool isIndexFailure(const QSqlError& e)
{
    bool known = false;
    const int code = e.nativeErrorCode().toInt(&known) & 0xFF;
    return !known || isDamage(e) || code == 10 /* I/O error: the rows before it were written */ || !SqliteDb::isTransientError(e.nativeErrorCode());
}
}  // namespace

// An older database has only the receiver's nickname. False: another program is writing; the next flush() tries it again.
bool ChatLogDb::addToUid()
{
    return db_.db().record(QStringLiteral("chat")).contains(QStringLiteral("to_uid")) || db_.exec(QStringLiteral("ALTER TABLE chat ADD COLUMN to_uid TEXT"));
}

bool ChatLogDb::open(const QString& path)
{
    if (!db_.open(path))
        return false;
    db_.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS chat(id INTEGER PRIMARY KEY, at INTEGER NOT NULL, server_uid TEXT, server_name TEXT, "
                            "channel TEXT, kind TEXT, from_nick TEXT, from_uid TEXT, to_nick TEXT, text TEXT, mine INTEGER, "
                            "text_fold TEXT, from_fold TEXT, to_fold TEXT, channel_fold TEXT)"));
    toUid_ = addToUid();
    if (!toUid_)
        db_.setBusyTimeout(SqliteDb::kBriefMs);  // waited long enough: TeamSpeak is starting
    db_.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS chat_at ON chat(at)"));
    db_.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS chat_server ON chat(server_uid, at)"));
    prepareMeta(db_.db());
    // Rows folded by an older searchFold (once per database): the trigram index was built from the old folds, and a
    // contentless index can only forget a row it is given exactly, so it is marked to be built again in the same step.
    refoldStoredText(db_.db(), QStringLiteral("chat"),
                     {{QStringLiteral("text"), QStringLiteral("text_fold")}, {QStringLiteral("from_nick"), QStringLiteral("from_fold")},
                      {QStringLiteral("to_nick"), QStringLiteral("to_fold")}, {QStringLiteral("channel"), QStringLiteral("channel_fold")}},
                     kRebuild());
    {
        QSqlQuery q(db_.db());
        maxId_ = q.exec(QStringLiteral("SELECT IFNULL(MAX(id), 0) FROM chat")) && q.next() ? q.value(0).toLongLong() : 0;
    }
    dropOldIndex_ = sqliteTableExists(db_.db(), QStringLiteral("chat_fts"));
    indexOnDisk_ = sqliteTableExists(db_.db(), QStringLiteral("chat_tri"));
    fts_ = openIndex();
    rebuildMarked_ = metaValue(db_.db(), kRebuild()) != 0;
    indexedTo_ = fts_ ? metaValue(db_.db(), kIndexedTo()) : 0;
    db_.setBusyTimeout(SqliteDb::kBriefMs);  // from here on timers and searches use it
    return true;
}

// Makes the trigram index usable, if this SQLite has FTS5 (an older build without it searches with LIKE alone). It is
// created, or built again from the start when it was marked (it failed last time, or the folds changed) or made by
// another version of trigramDocument: all in one transaction, so an empty index never counts as a complete one.
bool ChatLogDb::openIndex()
{
    const QSqlDatabase d = db_.db();
    // (an index without a version is one of the first, made by version 1)
    const bool rebuild = indexOnDisk_ && (metaValue(d, kRebuild()) != 0 || metaValue(d, kVersion(), 1) != kIndexVersion);
    if (indexOnDisk_ && !rebuild)
        return true;
    QSqlError error;
    SqliteTransaction t(d);
    if (t.active()) {
        QSqlQuery q(d);
        const auto run = [&](const QString& sql) {
            if (q.exec(sql))
                return true;
            error = q.lastError();
            return false;
        };
        if ((!rebuild || run(QStringLiteral("DROP TABLE chat_tri"))) &&
            run(QStringLiteral("CREATE VIRTUAL TABLE chat_tri USING fts5(g, content='', detail=none)")) &&
            setMetaValue(d, kVersion(), kIndexVersion, &error) && setMetaValue(d, kIndexedTo(), 0, &error) &&
            setMetaValue(d, kRebuild(), 0, &error) && t.commit()) {
            indexOnDisk_ = true;
            if (rebuild)
                logInfo(tag(), QStringLiteral("Rebuilding the chat log search index"));
            return true;
        }
    }
    logWarning(tag(), QStringLiteral("The chat log search index is off until the next start (%1); searching still works, slower.")
                          .arg((t.error().isValid() ? t.error() : error).text()));
    return false;
}

void ChatLogDb::close()
{
    if (db_.isOpen())
        db_.setBusyTimeout(SqliteDb::kPatientMs);  // the last chance to write
    if (!flush() && !pending_.isEmpty())
        logWarning(tag(), QStringLiteral("%1 messages could not be written at close").arg(pending_.size()));
    pending_.clear();
    pruning_ = false;
    backoff_ = WriteBackoff();
    db_.close();
}

// The index is damaged while the table works (outside a transaction).
void ChatLogDb::indexFailed(const QString& why)
{
    logError(tag(), QStringLiteral("The chat log search index failed (%1) and is off until the next start (it is rebuilt then); searching still works, slower.").arg(why));
    fts_ = false;
    rebuildMarked_ = setMetaValue(db_.db(), kRebuild(), 1);  // if not now, then with the next write
}

// Inside a transaction that changes rows while the index is not kept up to date.
bool ChatLogDb::markRebuild(QSqlError* error)
{
    return fts_ || !indexOnDisk_ || rebuildMarked_ || setMetaValue(db_.db(), kRebuild(), 1, error);
}

void ChatLogDb::add(const ChatEntry& e)
{
    if (pending_.size() >= kMaxPending) {  // the database has not been writable for a long time
        pending_.removeFirst();
        if (!overflowLogged_)
            logWarning(tag(), QStringLiteral("The chat log cannot be written; the oldest unsaved messages are dropped"));
        overflowLogged_ = true;
    }
    pending_.append(e);
}

bool ChatLogDb::flushIfDue() { return backoff_.due(monoMs()) && flush(); }

bool ChatLogDb::flush()
{
    if (pending_.isEmpty())
        return true;
    if (!db_.isOpen())
        return false;
    const QSqlDatabase d = db_.db();
    for (;;) {  // at most twice: a failing index is turned off and the messages are written without it
        enum { Written, Busy, IndexFailed } result = Written;  // not Written: everything is rolled back
        QSqlError error;
        qint64 indexedTo = indexedTo_, maxId = maxId_;
        bool toUid = toUid_;
        SqliteTransaction t(d);
        if (!t.active()) {
            result = Busy;
            error = t.error();
        } else if (!toUid && !(toUid = addToUid())) {
            result = Busy;  // (the reason is in the log)
        } else {
            QSqlQuery q(d), f(d);
            q.prepare(QStringLiteral("INSERT INTO chat(at, server_uid, server_name, channel, kind, from_nick, from_uid, to_nick, to_uid, text, mine, "
                                     "text_fold, from_fold, to_fold, channel_fold) VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
            if (fts_)
                f.prepare(QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(?, ?)"));
            for (const ChatEntry& e : std::as_const(pending_)) {
                const QString textFold = searchFold(e.text);
                for (const QVariant& v : QVariantList{e.at.toMSecsSinceEpoch(), e.serverUid, e.serverName, e.channelName, e.kind, e.fromNick, e.fromUid,
                                                      e.toNick, e.toUid, e.text, e.mine ? 1 : 0, textFold, searchFold(e.fromNick), searchFold(e.toNick),
                                                      searchFold(e.channelName)})
                    q.addBindValue(v);
                if (!q.exec()) {
                    if (SqliteDb::isTransientError(q.lastError().nativeErrorCode())) {
                        result = Busy;
                        error = q.lastError();
                        break;
                    }
                    logWarning(tag(), QStringLiteral("Dropped a message the database refused: %1").arg(q.lastError().text()));
                    continue;
                }
                const qint64 id = q.lastInsertId().toLongLong();
                maxId = std::max(maxId, id);
                // the index holds exactly the rows up to indexedTo: a new row joins it when it continues it (or reuses
                // a number below it); otherwise the index is still catching up and indexStep adds it later
                if (fts_ && id <= indexedTo + 1) {
                    f.addBindValue(id);
                    f.addBindValue(trigramDocument(textFold));
                    if (!f.exec()) {
                        error = f.lastError();
                        result = isIndexFailure(error) ? IndexFailed : Busy;
                        break;
                    }
                    indexedTo = std::max(indexedTo, id);
                }
            }
            if (result == Written && ((indexedTo != indexedTo_ && !setMetaValue(d, kIndexedTo(), indexedTo, &error)) || !markRebuild(&error)))
                result = Busy;
        }
        if (result == Written && !t.commit()) {
            error = t.error();
            result = fts_ && isIndexFailure(error) ? IndexFailed : Busy;  // FTS5 writes its pages at the commit
        }
        if (result == Written) {
            if (fts_)
                indexedTo_ = indexedTo;
            else
                rebuildMarked_ = indexOnDisk_;
            maxId_ = maxId;
            toUid_ = toUid;
            if (backoff_.succeeded())
                logInfo(tag(), QStringLiteral("The chat log can be written again; %1 messages written").arg(pending_.size()));
            overflowLogged_ = false;
            pending_.clear();
            return true;
        }
        t.rollback();
        if (result == IndexFailed) {
            indexFailed(error.text());
            continue;
        }
        if (backoff_.failed(monoMs()))  // once, not at every try
            logWarning(tag(), QStringLiteral("The chat log cannot be written now (%1); the messages are kept and written later").arg(error.text()));
        return false;
    }
}

int ChatLogDb::indexStep(int maxRows)
{
    if (!fts_ || !db_.isOpen() || maxRows <= 0)
        return 0;
    if (dropOldIndex_) {  // the word index of earlier versions: replaced by chat_tri
        dropOldIndex_ = false;
        db_.exec(QStringLiteral("DROP TABLE IF EXISTS chat_fts"));
        return 1;
    }
    if (indexedTo_ >= maxId_)
        return 0;
    const QSqlDatabase d = db_.db();
    SqliteTransaction t(d);
    if (!t.active())
        return 0;  // another program is writing
    QList<QPair<qint64, QString>> rows;
    {
        QSqlQuery q(d);
        q.prepare(QStringLiteral("SELECT id, text_fold FROM chat WHERE id > ? ORDER BY id LIMIT ?"));
        q.addBindValue(indexedTo_);
        q.addBindValue(maxRows);
        if (!q.exec())
            return 0;
        while (q.next())
            rows.append({q.value(0).toLongLong(), q.value(1).toString()});
    }
    const qint64 upTo = rows.isEmpty() ? maxId_ : rows.last().first;  // nothing left above: those rows were pruned
    QSqlError error;
    bool ok = true;
    {
        QSqlQuery f(d);
        f.prepare(QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(?, ?)"));
        for (const auto& r : std::as_const(rows)) {
            f.addBindValue(r.first);
            f.addBindValue(trigramDocument(r.second));
            if (!f.exec()) {
                error = f.lastError();
                ok = false;
                break;
            }
        }
    }
    ok = ok && setMetaValue(d, kIndexedTo(), upTo, &error);
    if (ok && !t.commit()) {
        error = t.error();
        ok = false;
    }
    if (!ok) {
        t.rollback();
        if (isIndexFailure(error))
            indexFailed(error.text());
        return 0;
    }
    indexedTo_ = upTo;
    if (indexedTo_ >= maxId_)
        logInfo(tag(), QStringLiteral("Chat log search index complete"));
    return std::max(1, static_cast<int>(rows.size()));
}

// A word in thousands of messages ("https"): through the index every one of them is read and sorted for each page, while
// going back from the newest message soon finds a page of them.
bool ChatLogDb::isCommon(const QString& text)
{
    constexpr int kCommon = 5000;
    const QString match = trigramQuery(searchFold(text.trimmed()));
    if (match.isEmpty())
        return false;  // (the index is not asked)
    QSqlQuery q(db_.db());
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM (SELECT 1 FROM chat_tri WHERE chat_tri MATCH ? LIMIT ?)"));
    q.addBindValue(match);
    q.addBindValue(kCommon);
    return q.exec() && q.next() && q.value(0).toInt() >= kCommon;
}

QList<ChatEntry> ChatLogDb::select(const ChatQuery& query, int limit, int offset, const ChatEntry* after, bool useIndex, bool* ok)
{
    QList<ChatEntry> out;
    const bool index = useIndex && fts_ && !isCommon(query.text);
    auto [where, binds] = buildChatWhere(query, index, indexedTo_ >= maxId_ ? std::numeric_limits<qint64>::max() : indexedTo_);
    if (after) {
        const QString page = query.oldestFirst ? QStringLiteral("at >= ? AND (at > ? OR id > ?)") : QStringLiteral("at <= ? AND (at < ? OR id < ?)");
        where = where.isEmpty() ? page : where + QStringLiteral(" AND ") + page;
        const qint64 at = after->at.toMSecsSinceEpoch();
        binds << at << at << after->id;
    }
    QSqlQuery q(db_.db());
    QString sql = QStringLiteral("SELECT id, at, server_uid, server_name, channel, kind, from_nick, from_uid, to_nick, text, mine, to_uid FROM chat%1 "
                                 "ORDER BY at %2, id %2 LIMIT ? OFFSET ?")
                      .arg(where.isEmpty() ? QString() : QStringLiteral(" WHERE ") + where, query.oldestFirst ? QStringLiteral("ASC") : QStringLiteral("DESC"));
    if (!toUid_)
        sql.replace(QLatin1String("to_uid"), QLatin1String("''"));  // the column could not be added yet
    if (q.prepare(sql)) {
        for (const QVariant& b : std::as_const(binds))
            q.addBindValue(b);
        q.addBindValue(limit);
        q.addBindValue(offset);
        q.exec();
        while (q.next()) {
            ChatEntry e;
            e.id = q.value(0).toLongLong();
            e.at = QDateTime::fromMSecsSinceEpoch(q.value(1).toLongLong());
            e.serverUid = q.value(2).toString();
            e.serverName = q.value(3).toString();
            e.channelName = q.value(4).toString();
            e.kind = q.value(5).toString();
            e.fromNick = q.value(6).toString();
            e.fromUid = q.value(7).toString();
            e.toNick = q.value(8).toString();
            e.text = q.value(9).toString();
            e.mine = q.value(10).toInt() != 0;
            e.toUid = q.value(11).toString();
            out.append(e);
        }
    }
    const QSqlError error = q.lastError();  // of the query, or of reading one of its rows
    bool read = !error.isValid();
    if (!read && index) {
        // e.g. a character the index's tokenizer splits differently: the LIKE alone is always right
        out = select(query, limit, offset, after, false, &read);
        if (read && isDamage(error))  // the rows are fine, the index is not: never searched again before it is rebuilt
            indexFailed(error.text());
    } else if (!read) {
        logWarning(tag(), QStringLiteral("The chat log could not be read: %1").arg(error.text()));
    }
    if (ok)
        *ok = read;
    return out;
}

QList<ChatEntry> ChatLogDb::find(const ChatQuery& query, int limit, int offset)
{
    flushIfDue();
    if (!db_.isOpen())
        return {};
    return select(query, limit, offset, nullptr, true);
}

QList<ChatEntry> ChatLogDb::page(const ChatQuery& query, int limit, const ChatEntry* after, bool* ok)
{
    if (ok)
        *ok = false;
    flushIfDue();
    if (!db_.isOpen())
        return {};
    return select(query, limit, 0, after, true, ok);
}

int ChatLogDb::count()
{
    flushIfDue();
    if (!db_.isOpen())
        return 0;
    QSqlQuery q(db_.db());
    return q.exec(QStringLiteral("SELECT COUNT(*) FROM chat")) && q.next() ? q.value(0).toInt() : 0;
}

bool ChatLogDb::beginPrune(qint64 maxRows, int maxDays)
{
    flushIfDue();
    pruning_ = false;
    if (!db_.isOpen() || (maxRows <= 0 && maxDays <= 0))
        return false;
    // rows with (at, id) <= (cutAt, cutId) go
    bool any = false;
    qint64 cutAt = 0, cutId = -1;
    if (maxDays > 0) {
        cutAt = QDateTime::currentDateTime().addDays(-maxDays).toMSecsSinceEpoch();  // at < cutAt (no id is <= -1)
        any = true;
    }
    if (maxRows > 0) {
        QSqlQuery q(db_.db());
        // cheap first: the id range holds at least as many numbers as there are rows (MAX and MIN are one look each only
        // when they are asked for apart)
        const qint64 span = q.exec(QStringLiteral("SELECT IFNULL((SELECT MAX(id) FROM chat) - (SELECT MIN(id) FROM chat) + 1, 0)")) && q.next() ? q.value(0).toLongLong() : 0;
        const auto nth = [&](qint64 offset, qint64* at, qint64* id) {  // the (offset+1)-th newest row
            q.prepare(QStringLiteral("SELECT at, id FROM chat ORDER BY at DESC, id DESC LIMIT 1 OFFSET ?"));
            q.addBindValue(offset);
            if (!q.exec() || !q.next())
                return false;
            *at = q.value(0).toLongLong();
            *id = q.value(1).toLongLong();
            return true;
        };
        qint64 at = 0, id = 0;
        if (span > maxRows && nth(maxRows, &at, &id)) {  // over the limit
            const qint64 keep = maxRows >= 100 ? maxRows - maxRows / 100 : maxRows;
            if (keep == maxRows || nth(keep, &at, &id)) {
                if (!any || at > cutAt || (at == cutAt && id > cutId)) {
                    cutAt = at;
                    cutId = id;
                }
                any = true;
            }
        }
    }
    pruning_ = any;
    pruneAt_ = cutAt;
    pruneId_ = cutId;
    return any;
}

int ChatLogDb::pruneStep(int maxDelete)
{
    if (!pruning_ || !db_.isOpen() || maxDelete <= 0)
        return 0;
    const QSqlDatabase d = db_.db();
    QList<QPair<qint64, QString>> rows;
    {
        QSqlQuery q(d);
        q.prepare(QStringLiteral("SELECT id, text_fold FROM chat WHERE at <= ? AND (at < ? OR id <= ?) ORDER BY at, id LIMIT ?"));
        q.addBindValue(pruneAt_);
        q.addBindValue(pruneAt_);
        q.addBindValue(pruneId_);
        q.addBindValue(maxDelete);
        q.exec();
        while (q.next())
            rows.append({q.value(0).toLongLong(), q.value(1).toString()});
        if (rows.isEmpty() && q.lastError().isValid())
            logWarning(tag(), QStringLiteral("Pruning failed: %1").arg(q.lastError().text()));
    }
    if (rows.isEmpty()) {
        pruning_ = false;
        return 0;
    }
    for (;;) {  // at most twice: a failing index is turned off and the rows are deleted without it
        SqliteTransaction t(d);
        if (!t.active())
            return 0;  // another program is writing: still pruning(), tried again later
        QSqlError error;
        bool ok = true, index = false;  // index: the statement that failed is one of the index
        {
            QSqlQuery del(d), f(d);
            del.prepare(QStringLiteral("DELETE FROM chat WHERE id = ?"));
            if (fts_)  // a contentless index forgets a row by being told its exact document
                f.prepare(QStringLiteral("INSERT INTO chat_tri(chat_tri, rowid, g) VALUES('delete', ?, ?)"));
            for (const auto& r : std::as_const(rows)) {
                if (fts_ && r.first <= indexedTo_) {
                    f.addBindValue(r.first);
                    f.addBindValue(trigramDocument(r.second));
                    if (!f.exec()) {
                        error = f.lastError();
                        ok = false;
                        index = true;
                        break;
                    }
                }
                del.addBindValue(r.first);
                if (!del.exec()) {
                    error = del.lastError();
                    ok = false;
                    break;
                }
            }
        }
        ok = ok && markRebuild(&error);  // the index keeps documents of rows that are gone
        if (ok && !t.commit()) {
            error = t.error();
            ok = false;
            index = fts_;  // FTS5 writes its pages at the commit
        }
        if (ok) {
            if (!fts_)
                rebuildMarked_ = indexOnDisk_;
            return rows.size();
        }
        t.rollback();
        if (index && isIndexFailure(error)) {
            indexFailed(error.text());
            continue;
        }
        pruning_ = false;  // tried again at the next prune
        logWarning(tag(), QStringLiteral("Pruning failed: %1").arg(error.text()));
        return 0;
    }
}

int ChatLogDb::prune(qint64 maxRows, int maxDays)
{
    if (!beginPrune(maxRows, maxDays))
        return 0;
    int deleted = 0;
    for (int n; (n = pruneStep(5000)) > 0;)
        deleted += n;
    return deleted;
}

QList<QPair<QString, QString>> ChatLogDb::servers()
{
    flushIfDue();
    QList<QPair<QString, QString>> out;
    if (!db_.isOpen())
        return out;
    QSqlQuery q(db_.db());
    // One seek per server through the index chat_server(server_uid, at), never a pass over the whole log: the next
    // server is the smallest UID above the last one, its name the newest one known.
    if (q.exec(QStringLiteral("WITH RECURSIVE s(uid) AS (SELECT MIN(server_uid) FROM chat WHERE server_uid > '' UNION ALL "
                              "SELECT (SELECT MIN(server_uid) FROM chat WHERE server_uid > s.uid) FROM s WHERE s.uid IS NOT NULL) "
                              "SELECT uid, (SELECT server_name FROM chat WHERE server_uid = s.uid AND server_name <> '' ORDER BY at DESC LIMIT 1) "
                              "FROM s WHERE uid IS NOT NULL ORDER BY 2, 1")))
        while (q.next())
            out.append({q.value(0).toString(), q.value(1).toString()});
    return out;
}

}  // namespace doa
