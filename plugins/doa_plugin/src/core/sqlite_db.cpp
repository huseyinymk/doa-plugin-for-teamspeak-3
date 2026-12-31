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
#include "core/sqlite_db.h"

#include "core/logger.h"

#include <QDir>
#include <QFileInfo>
#include <QList>
#include <QSqlQuery>
#include <QVariant>

namespace doa {

namespace {
QList<SqliteDb*>& openDbs()
{
    static QList<SqliteDb*> list;  // our own objects only (nothing of Qt's)
    return list;
}
}  // namespace

bool SqliteDb::open(const QString& path)
{
    close();
    QDir().mkpath(QFileInfo(path).absolutePath());
    const QString name = QString::fromLatin1("doa_%1_%2").arg(tag_).arg(reinterpret_cast<quintptr>(this), 0, 16);
    {
        QSqlDatabase d = QSqlDatabase::addDatabase(QString::fromLatin1("QSQLITE"), name);
        d.setDatabaseName(path);
        d.setConnectOptions(QString::fromLatin1("QSQLITE_BUSY_TIMEOUT=%1").arg(kPatientMs));
        if (!d.open()) {
            lastError_ = d.lastError().text();
            logError(QStringLiteral("db"), QStringLiteral("Cannot open %1: %2").arg(path, lastError_));
            d = QSqlDatabase();
            QSqlDatabase::removeDatabase(name);
            return false;
        }
    }
    name_ = name;
    openDbs().append(this);
    if (!exec(QStringLiteral("PRAGMA journal_mode=WAL")) && lastCode_ == QLatin1String("26")) {  // SQLITE_NOTADB: seen at the first statement
        logError(QStringLiteral("db"), QStringLiteral("%1 is damaged: it is no database any more. It stays as it is.").arg(path));
        close();
        return false;
    }
    exec(QStringLiteral("PRAGMA synchronous=NORMAL"));
    return true;
}

void SqliteDb::close()
{
    if (name_.isEmpty())
        return;
    openDbs().removeAll(this);
    {
        QSqlDatabase d = QSqlDatabase::database(name_, false);
        if (d.isOpen())
            d.close();
    }
    QSqlDatabase::removeDatabase(name_);
    name_.clear();
}

int SqliteDb::closeAll()
{
    const QList<SqliteDb*> still = openDbs();
    for (SqliteDb* db : still) {
        logWarning(QStringLiteral("db"), QStringLiteral("Closing the %1 database left open at shutdown").arg(db->tag_));
        db->close();
    }
    return still.size();
}

bool SqliteDb::isTransientError(const QString& nativeCode)
{
    // primary codes: 5 BUSY, 6 LOCKED, 7 NOMEM, 8 READONLY, 9 INTERRUPT, 10 IOERR, 11 CORRUPT, 13 FULL, 14 CANTOPEN,
    // 15 PROTOCOL, 26 NOTADB
    // (an extended code carries the primary one in its low byte)
    bool ok = false;
    const int code = nativeCode.toInt(&ok);
    if (!ok)
        return true;  // unknown: keep the data
    switch (code & 0xFF) {
        case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 13: case 14: case 15: case 26: return true;
        default: return false;
    }
}

void SqliteDb::setBusyTimeout(int ms) { exec(QStringLiteral("PRAGMA busy_timeout=%1").arg(ms)); }

bool SqliteDb::exec(const QString& sql)
{
    if (!isOpen())
        return false;
    QSqlQuery q(db());
    if (q.exec(sql))
        return true;
    lastError_ = q.lastError().text();
    lastCode_ = q.lastError().nativeErrorCode();
    logWarning(QStringLiteral("db"), QStringLiteral("%1 failed: %2").arg(sql.left(80), lastError_));
    return false;
}

SqliteTransaction::SqliteTransaction(const QSqlDatabase& db) : db_(db) { active_ = run(QStringLiteral("BEGIN IMMEDIATE")); }

bool SqliteTransaction::run(const QString& sql)
{
    // not QSqlDatabase::transaction()/commit(): those lose SQLite's error code
    QSqlQuery q(db_);
    if (q.exec(sql))
        return true;
    error_ = q.lastError();
    return false;
}

bool SqliteTransaction::commit()
{
    if (!active_ || !run(QStringLiteral("COMMIT")))
        return false;
    active_ = false;
    return true;
}

void SqliteTransaction::rollback()
{
    if (!active_)
        return;
    active_ = false;
    QSqlQuery(db_).exec(QStringLiteral("ROLLBACK"));  // fails when SQLite already rolled back by itself: the same result
}

bool sqliteTableExists(const QSqlDatabase& db, const QString& table)
{
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ?"));
    q.addBindValue(table);
    return q.exec() && q.next();
}

bool prepareMeta(const QSqlDatabase& db)
{
    const bool old = sqliteTableExists(db, QStringLiteral("doa_meta"));
    if (!old && sqliteTableExists(db, QStringLiteral("meta")))
        return true;
    SqliteTransaction t(db);
    QSqlQuery q(db);
    // an existing doa_meta was written by an older version after anything of the same name in meta: its values win
    if (t.active() && q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS meta(key TEXT PRIMARY KEY, value INTEGER)")) &&
        (!old || (q.exec(QStringLiteral("INSERT OR REPLACE INTO meta(key, value) SELECT key, value FROM doa_meta")) &&
                  q.exec(QStringLiteral("DROP TABLE doa_meta")))) &&
        t.commit())
        return true;
    logWarning(QStringLiteral("db"), QStringLiteral("Could not prepare the meta table: %1").arg((t.error().isValid() ? t.error() : q.lastError()).text()));
    return false;
}

qint64 metaValue(const QSqlDatabase& db, const QString& key, qint64 fallback)
{
    QSqlQuery q(db);
    q.prepare(QStringLiteral("SELECT value FROM meta WHERE key = ?"));
    q.addBindValue(key);
    return q.exec() && q.next() ? q.value(0).toLongLong() : fallback;
}

bool setMetaValue(const QSqlDatabase& db, const QString& key, qint64 value, QSqlError* error)
{
    QSqlQuery q(db);
    q.prepare(QStringLiteral("INSERT OR REPLACE INTO meta(key, value) VALUES(?, ?)"));
    q.addBindValue(key);
    q.addBindValue(value);
    if (q.exec())
        return true;
    if (error)
        *error = q.lastError();
    return false;
}

}  // namespace doa
