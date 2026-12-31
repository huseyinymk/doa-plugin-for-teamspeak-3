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

#include <QSqlDatabase>
#include <QSqlError>
#include <QString>

namespace doa {

// One SQLite file opened through Qt's QSQLITE driver (shipped with TeamSpeak).
// Qt keeps every connection in a global dictionary that outlives this DLL, so: the connection name is built at run
// time (never a literal of this DLL), the default connection is never used (TeamSpeak may use it), and close() —
// called at the latest in the module's shutdown() — closes and removes the connection. No QSqlQuery may outlive it.
class SqliteDb {
  public:
    explicit SqliteDb(const char* tag) : tag_(QString::fromLatin1(tag)) {}
    ~SqliteDb() { close(); }
    SqliteDb(const SqliteDb&) = delete;
    SqliteDb& operator=(const SqliteDb&) = delete;

    bool open(const QString& path);  // creates the file; WAL journal; false for a file that is no database
    void close();
    bool isOpen() const { return !name_.isEmpty(); }
    QSqlDatabase db() const { return QSqlDatabase::database(name_, false); }
    bool exec(const QString& sql);  // one statement without results; logs errors
    const QString& lastError() const { return lastError_; }

    // How long a statement waits while another program holds the lock. Everything here runs on TeamSpeak's GUI thread:
    // opening, closing and what the user saves take the patient wait (as after open()); work on timers and searches
    // takes the brief one and tries again later.
    static constexpr int kPatientMs = 3000;
    static constexpr int kBriefMs = 50;
    void setBusyTimeout(int ms);

    // ts3plugin_shutdown, after every module's shutdown: closes whatever is still open (a module whose shutdown
    // failed), so no connection is left for the static destructors at DLL unload. Returns how many were closed.
    static int closeAll();

    // SQLite result codes (QSqlError::nativeErrorCode) that are about the database (busy, full, damaged) rather than about
    // one bad row: the data is kept and tried again later.
    static bool isTransientError(const QString& nativeCode);

  private:
    QString tag_, name_, lastError_, lastCode_;
};

// A write transaction. It takes the write lock at once (BEGIN IMMEDIATE), so a database that another program is writing
// is found busy before any work is done. Rolled back unless commit() succeeded.
class SqliteTransaction {
  public:
    explicit SqliteTransaction(const QSqlDatabase& db);
    ~SqliteTransaction() { rollback(); }
    SqliteTransaction(const SqliteTransaction&) = delete;
    SqliteTransaction& operator=(const SqliteTransaction&) = delete;

    bool active() const { return active_; }  // false: could not be started (error()), committed or rolled back
    bool commit();
    void rollback();
    const QSqlError& error() const { return error_; }  // why it could not be started or committed

  private:
    bool run(const QString& sql);
    QSqlDatabase db_;
    QSqlError error_;
    bool active_ = false;
};

// The one key-value table of a DOA database: meta(key, value INTEGER).
// prepareMeta creates it; an older database also has doa_meta (the fold versions), whose rows move into it once.
bool prepareMeta(const QSqlDatabase& db);
qint64 metaValue(const QSqlDatabase& db, const QString& key, qint64 fallback = 0);
bool setMetaValue(const QSqlDatabase& db, const QString& key, qint64 value, QSqlError* error = nullptr);
bool sqliteTableExists(const QSqlDatabase& db, const QString& table);

}  // namespace doa
