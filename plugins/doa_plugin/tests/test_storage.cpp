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
#include "test_registry.h"

#include "log_file.h"

#include "core/chat_log_db.h"
#include "core/client_db.h"
#include "core/logger.h"
#include "logic/chatlog/chat_query.h"
#include "logic/text_fold.h"
#include "logic/write_backoff.h"

#include <QElapsedTimer>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSet>
#include <QSqlRecord>
#include <QTemporaryDir>
#include <QtTest>

using namespace doa;

namespace {
const QChar kAcute(0x0301);
QString cafeDecomposed() { return QStringLiteral("Cafe") + kAcute; }
QString oldCafeFold() { return QStringLiteral("cafe") + kAcute; }  // folded before searchFold normalised to NFC (version 1)
QString sqlText(const QString& s) { return QLatin1Char('\'') + QString(s).replace(QLatin1Char('\''), QStringLiteral("''")) + QLatin1Char('\''); }

// Another program's connection to a database file.
class Other {
  public:
    explicit Other(const QString& path)
    {
        QSqlDatabase d = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        d.setDatabaseName(path);
        if (!d.open())
            failed(QStringLiteral("cannot open ") + path, d.lastError());
    }
    ~Other()
    {
        QSqlDatabase::database(name_).close();
        QSqlDatabase::removeDatabase(name_);
    }
    void exec(const QStringList& statements)
    {
        QSqlQuery q(QSqlDatabase::database(name_));
        for (const QString& s : statements)
            if (!q.exec(s))
                failed(s, q.lastError());
    }
    QVariant value(const QString& query)
    {
        QSqlQuery q(QSqlDatabase::database(name_));
        if (!q.exec(query))
            failed(query, q.lastError());
        return q.next() ? q.value(0) : QVariant();
    }
    // every row of a table as one text
    QStringList rows(const QString& query)
    {
        QSqlQuery q(QSqlDatabase::database(name_));
        if (!q.exec(query))
            failed(query, q.lastError());
        QStringList out;
        while (q.next()) {
            QStringList cells;
            for (int i = 0; i < q.record().count(); ++i)
                cells << q.value(i).toString();
            out << cells.join(QLatin1Char('|'));
        }
        return out;
    }
    bool tableExists(const QString& table) { return value(QStringLiteral("SELECT 1 FROM sqlite_master WHERE name = '%1'").arg(table)).isValid(); }

  private:
    static void failed(const QString& what, const QSqlError& e) { QTest::qFail(qPrintable(what + QStringLiteral(": ") + e.text()), __FILE__, __LINE__); }
    QString name_ = QStringLiteral("test_other");
};

// An older chatlog.db: the trigram index with its bookkeeping in `meta`, the
// fold version in `doa_meta`. Rows: 1..n "elephant <id>" (ASCII), then `extra` statements.
QStringList oldChatLog(int n, int foldVersion, const QStringList& extra = {})
{
    QStringList s{QStringLiteral("PRAGMA journal_mode=WAL"),
                  QStringLiteral("CREATE TABLE chat(id INTEGER PRIMARY KEY, at INTEGER NOT NULL, server_uid TEXT, server_name TEXT, channel TEXT, kind TEXT, "
                                 "from_nick TEXT, from_uid TEXT, to_nick TEXT, text TEXT, mine INTEGER, text_fold TEXT, from_fold TEXT, to_fold TEXT, channel_fold TEXT)"),
                  QStringLiteral("CREATE INDEX chat_at ON chat(at)"),
                  QStringLiteral("CREATE INDEX chat_server ON chat(server_uid, at)"),
                  QStringLiteral("CREATE TABLE meta(key TEXT PRIMARY KEY, value INTEGER)"),
                  QStringLiteral("PRAGMA user_version=2"),
                  QStringLiteral("CREATE TABLE doa_meta(key TEXT PRIMARY KEY, value INTEGER)"),
                  QStringLiteral("INSERT INTO doa_meta VALUES('chat_fold', %1)").arg(foldVersion),
                  QStringLiteral("CREATE VIRTUAL TABLE chat_tri USING fts5(g, content='', detail=none)"),
                  QStringLiteral("INSERT INTO meta VALUES('tri_version', 1)")};
    for (int i = 1; i <= n; ++i) {
        const QString text = QStringLiteral("elephant %1").arg(i);
        s << QStringLiteral("INSERT INTO chat VALUES(%1, %2, 'S1', 'One', 'Lobby', 'channel', 'Ali', 'U1=', '', '%3', 0, '%3', 'ali', '', 'lobby')")
                 .arg(i).arg(1000 * i).arg(text)
          << QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(%1, '%2')").arg(i).arg(trigramDocument(text));
    }
    return s + extra;
}
// a row whose fold is of version 1, indexed with it
QStringList oldFoldRow(int id)
{
    return {QStringLiteral("INSERT INTO chat VALUES(%1, %2, 'S1', 'One', 'Lobby', 'channel', 'Ali', 'U1=', '', %3, 0, %4, 'ali', '', 'lobby')")
                .arg(id).arg(1000 * id).arg(sqlText(cafeDecomposed()), sqlText(oldCafeFold())),
            QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(%1, %2)").arg(id).arg(sqlText(trigramDocument(oldCafeFold())))};
}
QString indexedTo(int id) { return QStringLiteral("INSERT INTO meta VALUES('tri_indexed_to', %1)").arg(id); }

int found(ChatLogDb& db, const QString& text)
{
    ChatQuery q;
    q.text = text;
    return db.find(q, 1000, 0).size();
}
ChatEntry chatEntry(const QDateTime& at, const QString& text)
{
    ChatEntry e;
    e.at = at;
    e.serverUid = QStringLiteral("S1");
    e.serverName = QStringLiteral("One");
    e.kind = QStringLiteral("channel");
    e.fromNick = QStringLiteral("Ali");
    e.text = text;
    return e;
}
// (the columns of the older database; a newer version may add some)
const QString kChatRows = QStringLiteral("SELECT id, at, server_uid, server_name, channel, kind, from_nick, from_uid, to_nick, text, mine, text_fold, from_fold, to_fold, "
                                         "channel_fold FROM chat ORDER BY id");
}  // namespace

// The two databases on disk (chatlog.db, clients.db): opening one that is in use keeps every row, and an upkeep step
// that fails half way leaves nothing half done.
class StorageTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    int n_ = 0;
    QString path_;

  private slots:
    void init() { path_ = dir_.filePath(QStringLiteral("db-%1.db").arg(++n_)); }

    void chatLogInUseKeepsEveryRow()
    {
        QStringList before;
        {
            Other o(path_);
            // the last row's fold is deliberately not what searchFold makes: it must not be touched (fold version 2 is
            // recorded, so nothing is folded again)
            o.exec(oldChatLog(40, 2, {QStringLiteral("INSERT INTO chat VALUES(41, 41000, 'S1', 'One', 'Lobby', 'channel', 'Ali', 'U1=', '', %1, 0, 'kept as it is', 'ali', '', 'lobby')")
                                            .arg(sqlText(cafeDecomposed())),
                                        QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(41, %1)").arg(sqlText(trigramDocument(QStringLiteral("kept as it is")))),
                                        indexedTo(41)}));
            before = o.rows(kChatRows);
        }
        QCOMPARE(before.size(), 41);
        for (int round = 0; round < 2; ++round) {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            QVERIFY(db.hasFts());
            QVERIFY(db.indexComplete());  // the index is the one that was there, not built again
            QCOMPARE(found(db, QStringLiteral("lephan")), 40);
            QCOMPARE(db.count(), 41);
            db.close();
            Other o(path_);
            QCOMPARE(o.rows(kChatRows), before);
            QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'chat_fold'")).toInt(), 2);
            QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'tri_indexed_to'")).toInt(), 41);
            QCOMPARE(o.value(QStringLiteral("SELECT COUNT(*) FROM chat_tri WHERE chat_tri MATCH '\"pha\"'")).toInt(), 40);
            QVERIFY(!o.tableExists(QStringLiteral("doa_meta")));  // one key-value table
        }
        // and it goes on: new messages are added and found beside the old ones
        ChatLogDb db;
        QVERIFY(db.open(path_));
        db.add(chatEntry(QDateTime::currentDateTime(), QStringLiteral("a new elephant")));
        QCOMPARE(found(db, QStringLiteral("lephan")), 41);
        QCOMPARE(db.count(), 42);
        db.close();
    }

    void clientDatabaseInUseKeepsEveryRow()
    {
        const QString nicks = QStringLiteral("SELECT * FROM nicks ORDER BY uid, nickname"), notes = QStringLiteral("SELECT * FROM notes ORDER BY uid");
        QStringList nicksBefore, notesBefore;
        {
            Other o(path_);
            o.exec({QStringLiteral("PRAGMA journal_mode=WAL"),
                    QStringLiteral("CREATE TABLE nicks(uid TEXT NOT NULL, nickname TEXT NOT NULL, name_fold TEXT NOT NULL, server_uid TEXT NOT NULL, "
                                   "server_name TEXT, first_seen INTEGER NOT NULL, last_seen INTEGER NOT NULL, PRIMARY KEY(uid, nickname, server_uid))"),
                    QStringLiteral("CREATE INDEX nicks_last ON nicks(uid, last_seen)"),
                    QStringLiteral("CREATE TABLE notes(uid TEXT PRIMARY KEY, note TEXT, tags TEXT, updated INTEGER)"),
                    QStringLiteral("PRAGMA user_version=1"),
                    QStringLiteral("CREATE TABLE doa_meta(key TEXT PRIMARY KEY, value INTEGER)"),
                    QStringLiteral("INSERT INTO doa_meta VALUES('nicks_fold', 2)"),
                    QStringLiteral("INSERT INTO nicks VALUES('U1=', 'Ali', 'ali', 'S1', 'One', 1000, 2000)"),
                    QStringLiteral("INSERT INTO nicks VALUES('U1=', 'Ali2', 'ali2', 'S1', 'One', 2000, 3000)"),
                    QStringLiteral("INSERT INTO nicks VALUES('U2=', %1, 'kept as it is', '', NULL, 5, 6)").arg(sqlText(cafeDecomposed())),
                    QStringLiteral("INSERT INTO notes VALUES('U1=', 'a note', 'friend', 99)")});
            nicksBefore = o.rows(nicks);
            notesBefore = o.rows(notes);
        }
        for (int round = 0; round < 2; ++round) {
            ClientDb db;
            QVERIFY(db.open(path_));
            QCOMPARE(db.history(QStringLiteral("U1=")).size(), 2);
            QCOMPARE(db.note(QStringLiteral("U1=")), QStringLiteral("a note"));
            db.close();
            Other o(path_);
            QCOMPARE(o.rows(nicks), nicksBefore);
            QCOMPARE(o.rows(notes), notesBefore);
            QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'nicks_fold'")).toInt(), 2);
            QVERIFY(!o.tableExists(QStringLiteral("doa_meta")));
        }
    }

    void refoldAndItsRebuildMarkAreOneStep()
    {
        // the folds change, but "build the index again" cannot be written: without one transaction the index would keep
        // documents of the old folds for good
        {
            Other o(path_);
            o.exec(oldChatLog(3, 1, oldFoldRow(4) + QStringList{indexedTo(4),
                                          QStringLiteral("CREATE TRIGGER broken BEFORE INSERT ON meta WHEN NEW.key = 'tri_rebuild' BEGIN SELECT RAISE(ABORT, 'broken'); END")}));
        }
        {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            QCOMPARE(db.count(), 4);
            db.close();
            Other o(path_);
            QCOMPARE(o.value(QStringLiteral("SELECT text_fold FROM chat WHERE id = 4")).toString(), oldCafeFold());  // nothing half done
            QVERIFY(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'chat_fold'")).toInt() < kSearchFoldVersion);
            o.exec({QStringLiteral("DROP TRIGGER broken")});
        }
        // the next start does all of it
        ChatLogDb db;
        QVERIFY(db.open(path_));
        QVERIFY(!db.indexComplete());  // built again from the first row
        QCOMPARE(found(db, QString::fromUtf8("café")), 1);
        while (db.indexStep(2) > 0) {
        }
        QVERIFY(db.indexComplete());
        QCOMPARE(found(db, QString::fromUtf8("café")), 1);
        QCOMPARE(found(db, QStringLiteral("lephan")), 3);
        db.close();
        Other o(path_);
        QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'tri_rebuild'")).toInt(), 0);
        QCOMPARE(o.value(QStringLiteral("SELECT COUNT(*) FROM chat")).toInt(), 4);
    }

    void refoldThatFailsIsTriedAgain()
    {
        {
            Other o(path_);
            o.exec({QStringLiteral("CREATE TABLE nicks(uid TEXT NOT NULL, nickname TEXT NOT NULL, name_fold TEXT NOT NULL, server_uid TEXT NOT NULL, "
                                   "server_name TEXT, first_seen INTEGER NOT NULL, last_seen INTEGER NOT NULL, PRIMARY KEY(uid, nickname, server_uid))"),
                    QStringLiteral("INSERT INTO nicks VALUES('U1=', %1, %2, 'S1', 'One', 1, 2)").arg(sqlText(cafeDecomposed()), sqlText(oldCafeFold())),
                    QStringLiteral("CREATE TRIGGER broken BEFORE UPDATE ON nicks BEGIN SELECT RAISE(ABORT, 'broken'); END")});
        }
        {
            ClientDb db;
            QVERIFY(db.open(path_));
            db.close();
            Other o(path_);
            o.exec({QStringLiteral("DROP TRIGGER broken")});
        }
        ClientDb db;
        QVERIFY(db.open(path_));
        QCOMPARE(db.search(QString::fromUtf8("café"), 10).size(), 1);
        db.close();
    }

    void indexRebuildIsAllOrNothing()
    {
        // the rebuild is due, but its new starting point cannot be written: an empty index that counts as complete would
        // hide every row from searches
        {
            Other o(path_);
            o.exec(oldChatLog(5, 2, {indexedTo(5), QStringLiteral("INSERT INTO meta VALUES('tri_rebuild', 1)"),
                                       QStringLiteral("CREATE TRIGGER broken BEFORE INSERT ON meta WHEN NEW.key = 'tri_indexed_to' BEGIN SELECT RAISE(ABORT, 'broken'); END")}));
        }
        {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            QCOMPARE(found(db, QStringLiteral("lephan")), 5);
            QCOMPARE(db.prune(4, 0), 1);  // the log goes on without the index
            QCOMPARE(found(db, QStringLiteral("lephan")), 4);
            db.close();
            Other o(path_);
            QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'tri_rebuild'")).toInt(), 1);
            o.exec({QStringLiteral("DROP TRIGGER broken")});
        }
        ChatLogDb db;
        QVERIFY(db.open(path_));
        QVERIFY(!db.indexComplete());
        while (db.indexStep(2) > 0) {
        }
        QCOMPARE(found(db, QStringLiteral("lephan")), 4);
        db.close();
        Other o(path_);
        QCOMPARE(o.value(QStringLiteral("SELECT value FROM meta WHERE key = 'tri_rebuild'")).toInt(), 0);
        QCOMPARE(o.value(QStringLiteral("SELECT COUNT(*) FROM chat_tri WHERE chat_tri MATCH '\"pha\"'")).toInt(), 4);
    }

    void pruneGoesOnWithADamagedIndex()
    {
        {
            Other o(path_);
            o.exec(oldChatLog(50, 2, {indexedTo(50)}));
            o.exec({QStringLiteral("UPDATE chat_tri_data SET block = x'00'")});  // the index's own pages are damaged
        }
        {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            QCOMPARE(db.prune(20, 0), 30);  // the limit holds
            QCOMPARE(db.count(), 20);
            QCOMPARE(found(db, QStringLiteral("lephan")), 20);
            db.add(chatEntry(QDateTime::currentDateTime(), QStringLiteral("a new elephant")));
            QCOMPARE(found(db, QStringLiteral("lephan")), 21);
            db.close();
        }
        ChatLogDb db;  // the next start builds the index again
        QVERIFY(db.open(path_));
        QVERIFY(db.hasFts());
        QVERIFY(!db.indexComplete());
        while (db.indexStep(100) > 0) {
        }
        QCOMPARE(found(db, QStringLiteral("lephan")), 21);
        QCOMPARE(db.prune(10, 0), 11);
        db.close();
        Other o(path_);
        QCOMPARE(o.value(QStringLiteral("SELECT COUNT(*) FROM chat_tri WHERE chat_tri MATCH '\"pha\"'")).toInt(), 10);
    }

    void messagesAreKeptWithADamagedIndex()
    {
        // FTS5 may report the damage only when the transaction is committed: that is the index's failure, not a busy
        // database (which would be tried again for ever)
        {
            Other o(path_);
            o.exec(oldChatLog(5, 2, {indexedTo(5)}));
            o.exec({QStringLiteral("UPDATE chat_tri_data SET block = x'00'")});
        }
        ChatLogDb db;
        QVERIFY(db.open(path_));
        db.add(chatEntry(QDateTime::currentDateTime(), QStringLiteral("a new elephant")));
        for (int i = 0; i < 4 && db.pending() > 0; ++i)
            db.flush();
        QCOMPARE(db.pending(), 0);
        QCOMPARE(found(db, QStringLiteral("lephan")), 6);
        db.close();
    }

    void searchNoticesADamagedIndex()
    {
        // a quiet log: nothing is written for days, but every search runs into the damage and is slow
        {
            Other o(path_);
            o.exec(oldChatLog(50, 2, {indexedTo(50)}));
            o.exec({QStringLiteral("UPDATE chat_tri_data SET block = x'00' WHERE id > 10")});  // not its list of parts
        }
        {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            QCOMPARE(found(db, QStringLiteral("lephan")), 50);
            QVERIFY(!db.hasFts());
            db.close();
        }
        ChatLogDb db;
        QVERIFY(db.open(path_));
        QVERIFY(db.hasFts());
        while (db.indexStep(100) > 0) {
        }
        QCOMPARE(found(db, QStringLiteral("lephan")), 50);
        QVERIFY(db.hasFts());  // built again: searches use it
        db.close();
    }

    void clientWithManyNamesHidesNobody()
    {
        // a music bot is renamed with every song: its hundreds of names are one client in the results
        ClientDb db;
        QVERIFY(db.open(path_));
        const QDateTime t0(QDate(2026, 11, 24), QTime(12, 0, 0));
        db.record({QStringLiteral("U2="), QStringLiteral("Bot of Ali"), QStringLiteral("S1"), QStringLiteral("One"), t0});
        for (int i = 1; i <= 300; ++i)
            db.record({QStringLiteral("U1="), QStringLiteral("Bot plays %1").arg(i), QStringLiteral("S1"), QStringLiteral("One"), t0.addSecs(i)});
        const QList<SeenClient> seen = db.search(QStringLiteral("bot"), 10);
        QCOMPARE(seen.size(), 2);
        QCOMPARE(seen.at(0).nickname, QStringLiteral("Bot plays 300"));  // the newest name that matches
        QCOMPARE(seen.at(0).lastSeen, t0.addSecs(300));
        QCOMPARE(seen.at(1).uid, QStringLiteral("U2="));
        db.close();
    }

    void lockedDatabaseDoesNotHoldTeamSpeakUp()
    {
        QTemporaryDir logs;
        ChatLogDb chat;
        ClientDb clients;
        const QString clientsPath = path_ + QStringLiteral(".clients");
        QVERIFY(chat.open(path_));
        QVERIFY(clients.open(clientsPath));
        const QDateTime now = QDateTime::currentDateTime();
        Logger::init(logs.path());
        {
            Other o(path_);
            o.exec({QStringLiteral("ATTACH %1 AS c").arg(sqlText(clientsPath)), QStringLiteral("BEGIN IMMEDIATE")});
            chat.add(chatEntry(now, QStringLiteral("kept elephant")));
            clients.record({QStringLiteral("U1="), QStringLiteral("Ali"), QStringLiteral("S1"), QStringLiteral("One"), now});
            QElapsedTimer t;
            t.start();
            for (int i = 0; i < 5; ++i) {
                QVERIFY(!chat.flush());
                QVERIFY(!clients.flush());
            }
            QVERIFY2(t.elapsed() < 2000, qPrintable(QString::number(t.elapsed())));  // ten waits: not 3 s each
            QCOMPARE(found(chat, QStringLiteral("elephant")), 0);                    // searching does not wait either
            QCOMPARE(chat.pending() + clients.pending(), 2);
            o.exec({QStringLiteral("ROLLBACK")});
        }
        QVERIFY(chat.flush());
        QVERIFY(clients.flush());
        QCOMPARE(found(chat, QStringLiteral("elephant")), 1);
        QCOMPARE(clients.history(QStringLiteral("U1=")).size(), 1);
        chat.close();
        clients.close();
        Logger::shutdown();
        const QString text = readLogs(logs.path());
        QVERIFY2(text.count(QStringLiteral("WARNING")) == 2, qPrintable(text));  // once per database, not once per try
    }

    void failedWritesAreTriedLaterAndLater()
    {
        WriteBackoff b;
        QVERIFY(b.due(1000));
        QVERIFY(!b.succeeded());  // nothing had failed
        QVERIFY(b.failed(1000));  // the first failure is logged
        QVERIFY(!b.due(2999));
        QVERIFY(b.due(3000));
        QVERIFY(!b.failed(3000));  // the next ones are not
        QVERIFY(!b.due(6999));
        QVERIFY(b.due(7000));
        for (int i = 0; i < 20; ++i)
            QVERIFY(!b.failed(10000));
        QVERIFY(!b.due(39999));  // never longer than half a minute
        QVERIFY(b.due(40000));
        QVERIFY(b.succeeded());
        QVERIFY(b.due(0));
        QVERIFY(b.failed(50000));  // logged again after it worked
    }

    void upkeepWaitsForTheOtherProgram()
    {
        {
            Other o(path_);
            o.exec(oldChatLog(50, 2, {indexedTo(10)}));  // the index is still catching up
        }
        ChatLogDb db;
        QVERIFY(db.open(path_));
        QVERIFY(!db.indexComplete());
        QVERIFY(db.beginPrune(20, 0));
        {
            Other o(path_);
            o.exec({QStringLiteral("BEGIN IMMEDIATE")});
            QCOMPARE(db.pruneStep(100), 0);
            QVERIFY(db.pruning());  // not done: goes on later
            QCOMPARE(db.indexStep(100), 0);
            QVERIFY(!db.indexComplete());
            QVERIFY(db.hasFts());  // a busy database is not a broken index
            o.exec({QStringLiteral("ROLLBACK")});
        }
        QCOMPARE(db.pruneStep(100), 30);
        QCOMPARE(db.pruneStep(100), 0);
        QVERIFY(!db.pruning());
        while (db.indexStep(100) > 0) {
        }
        QVERIFY(db.indexComplete());
        QCOMPARE(found(db, QStringLiteral("lephan")), 20);
        db.close();
    }

    void serversShowTheirNewestName()
    {
        ChatLogDb db;
        QVERIFY(db.open(path_));
        const QDateTime t0(QDate(2026, 11, 24), QTime(12, 0, 0));
        const auto add = [&](const QString& uid, const QString& name, int secs) {
            ChatEntry e = chatEntry(t0.addSecs(secs), QStringLiteral("x"));
            e.serverUid = uid;
            e.serverName = name;
            db.add(e);
        };
        add(QStringLiteral("S1"), QStringLiteral("Zebra Server"), 0);
        add(QStringLiteral("S1"), QStringLiteral("Ant Server"), 10);  // renamed: the new name sorts before the old one
        add(QStringLiteral("S1"), QString(), 20);                     // the name was not known at that moment
        add(QStringLiteral("S2"), QStringLiteral("Middle"), 5);
        add(QString(), QString(), 6);  // no server: nothing to choose
        const QList<QPair<QString, QString>> want{{QStringLiteral("S1"), QStringLiteral("Ant Server")}, {QStringLiteral("S2"), QStringLiteral("Middle")}};
        QCOMPARE(db.servers(), want);
        db.close();
    }

    void serversOfABigLogQuickly()
    {
        ChatLogDb db;
        QVERIFY(db.open(path_));
        db.close();
        {
            Other o(path_);
            o.exec({QStringLiteral("WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 300000) "
                                   "INSERT INTO chat(at, server_uid, server_name, text, text_fold) SELECT i, 'S' || (i % 3), 'Server ' || (i % 3), 'some text', 'some text' FROM n")});
        }
        QVERIFY(db.open(path_));
        qint64 ms = std::numeric_limits<qint64>::max();
        for (int i = 0; i < 5; ++i) {  // the best of five: the PC may be busy with something else
            QElapsedTimer t;
            t.start();
            QCOMPARE(db.servers().size(), 3);
            ms = std::min(ms, t.elapsed());
        }
        db.close();
        QVERIFY2(ms < 20, qPrintable(QString::number(ms)));  // through the index, not through every row
    }

    void aWordInEveryMessageIsFoundQuickly()
    {
        // "https", "the": the index would name every row, and all of them would be read and sorted for each page
        constexpr int kRows = 200000;
        {
            Other o(path_);
            o.exec(oldChatLog(0, 2, {indexedTo(kRows + 1)}));
            o.exec({QStringLiteral("BEGIN"),
                    QStringLiteral("WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < %1) "
                                   "INSERT INTO chat(id, at, server_uid, kind, text, text_fold) SELECT i, i / 3, CASE WHEN i % 50 THEN 'S1' ELSE 'S2' END, 'channel', "
                                   "'some giraffe', 'some giraffe' FROM n").arg(kRows),
                    QStringLiteral("INSERT INTO chat_tri(rowid, g) SELECT id, '%1' FROM chat").arg(trigramDocument(QStringLiteral("some giraffe"))),
                    QStringLiteral("INSERT INTO chat(id, at, server_uid, kind, text, text_fold) VALUES(%1, 5, 'S1', 'channel', 'an okapi', 'an okapi')").arg(kRows + 1),
                    QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(%1, '%2')").arg(kRows + 1).arg(trigramDocument(QStringLiteral("an okapi"))),
                    QStringLiteral("COMMIT")});
        }
        ChatLogDb db;
        QVERIFY(db.open(path_));
        QVERIFY(db.indexComplete());
        ChatQuery q;
        q.text = QStringLiteral("giraffe");
        qint64 ms = std::numeric_limits<qint64>::max();
        for (int i = 0; i < 5; ++i) {
            QElapsedTimer t;
            t.start();
            const QList<ChatEntry> first = db.page(q, 500, nullptr);
            QCOMPARE(first.size(), 500);
            QCOMPARE(db.page(q, 500, &first.last()).size(), 500);
            ms = std::min(ms, t.elapsed());
        }
        QVERIFY2(ms < 100, qPrintable(QString::number(ms)));
        q.serverUid = QStringLiteral("S2");  // page by page: every row once
        QSet<qint64> ids;
        int rows = 0;
        for (QList<ChatEntry> page = db.page(q, 500, nullptr); !page.isEmpty(); page = db.page(q, 500, &page.last()))
            for (const ChatEntry& e : page) {
                ids.insert(e.id);
                ++rows;
            }
        QCOMPARE(rows, kRows / 50);
        QCOMPARE(ids.size(), kRows / 50);
        ChatQuery rare;
        rare.text = QStringLiteral("okapi");
        QCOMPARE(db.find(rare, 10, 0).size(), 1);
        db.close();
    }

    void aLogOf060LearnsTheReceiversId()
    {
        {
            Other o(path_);
            o.exec(oldChatLog(3, 2, {indexedTo(3)}));
        }
        for (int round = 0; round < 2; ++round) {
            ChatLogDb db;
            QVERIFY(db.open(path_));
            ChatEntry e = chatEntry(QDateTime::currentDateTime(), QStringLiteral("answer"));
            e.kind = QStringLiteral("private");
            e.toUid = QStringLiteral("U9=");
            db.add(e);
            ChatQuery q;
            q.person = QStringLiteral("U9=");
            QCOMPARE(db.find(q, 10, 0).size(), round + 1);
            QCOMPARE(db.count(), 4 + round);
            db.close();
        }
    }

    void theNewColumnWaitsForTheOtherProgram()
    {
        // another program writes while DOA adds the column for the receiver's ID: the log stays readable, and nothing is lost
        {
            Other o(path_);
            o.exec(oldChatLog(3, 2, {indexedTo(3)}));
        }
        ChatLogDb db;
        {
            Other o(path_);
            o.exec({QStringLiteral("BEGIN IMMEDIATE")});
            QVERIFY(db.open(path_));
            QCOMPARE(db.find(ChatQuery{}, 10, 0).size(), 3);
            db.add(chatEntry(QDateTime::currentDateTime(), QStringLiteral("a new elephant")));
            QVERIFY(!db.flush());
            o.exec({QStringLiteral("ROLLBACK")});
        }
        QVERIFY(db.flush());
        QCOMPARE(db.pending(), 0);
        QCOMPARE(db.find(ChatQuery{}, 10, 0).size(), 4);
        db.close();
    }

    void aFileThatIsNoDatabaseIsNotOpened()
    {
        // (counted as open, its messages were "kept and written later", and never were)
        QFile f(path_);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray(5000, 'x'));
        f.close();
        ChatLogDb chat;
        QVERIFY(!chat.open(path_));
        ClientDb clients;
        QVERIFY(!clients.open(path_));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray(5000, 'x'));
    }

    void damagedPagesDropNoMessages()
    {
        {
            Other o(path_);
            o.exec(oldChatLog(2000, 2, {indexedTo(2000), QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)")}));
        }
        QFile f(path_);
        QVERIFY(f.open(QIODevice::ReadWrite));
        QVERIFY(f.size() > 40000);
        f.seek(4096);  // everything after the first page (the table of contents)
        f.write(QByteArray(static_cast<int>(f.size() - 4096), '\x55'));
        f.close();
        QTemporaryDir logs;
        Logger::init(logs.path());
        ChatLogDb db;
        QVERIFY(db.open(path_));
        for (int i = 0; i < 3; ++i) {
            db.add(chatEntry(QDateTime::currentDateTime(), QStringLiteral("kept %1").arg(i)));
            db.flush();
        }
        QCOMPARE(db.pending(), 3);
        Logger::shutdown();
        const QString lines = readLogs(logs.path());
        QVERIFY2(!lines.contains("Dropped a message"), qPrintable(lines));
        QCOMPARE(lines.count("The chat log cannot be written now"), 1);
        db.close();
    }
};
DOA_TEST(StorageTests)
#include "test_storage.moc"
