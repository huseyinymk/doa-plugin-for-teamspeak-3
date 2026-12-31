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

#include "core/client_db.h"
#include "core/plugin.h"
#include "logic/clients/find_client.h"
#include "logic/text_fold.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using namespace doa;

class ClientDbTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path() const { return dir_.filePath(QStringLiteral("clients.db")); }
    const QDateTime t0{QDate(2026, 11, 24), QTime(10, 0, 0)};

  private slots:
    void cleanup() { QFile::remove(path()); }

    void recordKeepsFirstAndLastSeen()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"U1=", "Ali", "S1", "Server One", t0});
        db.record({"U1=", "Ali", "S1", "Server One", t0.addSecs(3600)});
        db.record({"U1=", "Ali2", "S1", "Server One", t0.addSecs(7200)});
        db.flush();
        const QList<NickRow> h = db.history("U1=");
        QCOMPARE(h.size(), 2);
        QCOMPARE(h.at(0).nickname, QString("Ali2"));  // newest first
        QCOMPARE(h.at(1).nickname, QString("Ali"));
        QCOMPARE(h.at(1).first, t0);
        QCOMPARE(h.at(1).last, t0.addSecs(3600));
        QCOMPARE(h.at(1).serverName, QString("Server One"));
        db.close();
    }

    void historyOrderedByLastSeen()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"U2=", "B", "S1", "One", t0.addSecs(10)});
        db.record({"U2=", "A", "S2", "Two", t0.addSecs(30)});
        db.record({"U2=", "C", "S1", "One", t0.addSecs(20)});
        db.flush();
        QStringList names;
        for (const NickRow& r : db.history("U2="))
            names << r.nickname;
        QCOMPARE(names, (QStringList{"A", "C", "B"}));
        QCOMPARE(db.lastSeen("U2=")->nickname, QString("A"));
        QVERIFY(!db.lastSeen("nobody").has_value());
        db.close();
    }

    void notesRoundTripWithTags()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        db.setNote("U3=", QString::fromUtf8("İyi oyuncu\nikinci satır"), {" admin ", "", QString::fromUtf8("arkadaş")});
        QCOMPARE(db.note("U3="), QString::fromUtf8("İyi oyuncu\nikinci satır"));
        QCOMPARE(db.tags("U3="), (QStringList{"admin", QString::fromUtf8("arkadaş")}));
        db.setNote("U3=", QString(), {});
        QCOMPARE(db.note("U3="), QString());
        QVERIFY(db.tags("U3=").isEmpty());
        db.close();
    }

    void databaseConnectionsAreRemovedOnClose()
    {
        {
            ClientDb db;
            QVERIFY(db.open(path()));
            db.record({"U4=", "X", "S1", "One", t0});
            QVERIFY(!db.history("U4=").isEmpty());  // pending sightings are visible (flushed on read)
            db.close();
        }
        for (const QString& c : QSqlDatabase::connectionNames())
            QVERIFY2(!c.startsWith(QLatin1String("doa_")), qPrintable(c));
        ClientDb again;  // the file keeps the data
        QVERIFY(again.open(path()));
        QCOMPARE(again.history("U4=").size(), 1);
        again.close();
    }

    void searchMatchesNameAndUidCaseInsensitive()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"AbCdEf=", "Ali", "S1", "One", t0});
        db.record({"XyZ123=", QString::fromUtf8("ŞULE İnce"), "S1", "One", t0});
        db.record({"Pct999=", "100%_sure", "S1", "One", t0});
        db.flush();
        QCOMPARE(db.search("ali", 10).size(), 1);
        QCOMPARE(db.search(QString::fromUtf8("şule ince"), 10).size(), 1);
        QCOMPARE(db.search("AbC", 10).size(), 1);  // UID prefix
        QCOMPARE(db.search("abc", 10).size(), 0);  // UIDs are case-sensitive
        QCOMPARE(db.search("%", 10).size(), 1);    // LIKE characters match literally
        QCOMPARE(db.search("_", 10).size(), 1);
        db.close();
    }

    void lastSeenCountsEveryName()
    {
        // "Ali" until September, "Veli" since: seen yesterday, whatever name was searched
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"U1=", "Ali", "S1", "One", t0});
        db.record({"U1=", "Veli", "S1", "One", t0.addDays(90)});
        db.record({"U2=", "Alina", "S1", "One", t0.addDays(30)});
        db.flush();
        const QList<SeenClient> found = db.search("ali", 10);
        QCOMPARE(found.size(), 2);
        QCOMPARE(found.first().nickname, QString("Ali"));  // the name that was searched, the latest first
        QCOMPARE(found.first().lastSeen, t0.addDays(90));
        QCOMPARE(db.search("ali", 1).first().uid, QString("U1="));
        db.close();
    }

    void findClientsOnlineFirstNoDuplicates()
    {
        const QList<FoundClient> online{{1, "S1", "Room", "Ali", "U1=", true, {}}, {2, "S2", "Lobby", "Veli", "U2=", true, {}},
                                        {1, "S1", "Room", "Bob", "U9=", true, {}}};
        const QList<FoundClient> seen{{0, "S1", "", "Ali old", "U1=", false, t0}, {0, "S3", "", QString::fromUtf8("Ayşe"), "U3=", false, t0},
                                      {0, "S3", "", QString::fromUtf8("Ayşe"), "U3=", false, t0.addSecs(-60)}};
        QList<FoundClient> r = findClients("a", online, seen);
        QCOMPARE(r.size(), 2);
        QCOMPARE(r.at(0).nickname, QString("Ali"));  // online first; the offline copy of U1 is dropped
        QVERIFY(r.at(0).online);
        QCOMPARE(r.at(1).uid, QString("U3="));  // once
        QVERIFY(!r.at(1).online);
        QCOMPARE(findClients(QString::fromUtf8("AYŞE"), online, seen).size(), 1);
        QCOMPARE(findClients("U2", online, seen).value(0).nickname, QString("Veli"));  // UID prefix
        QVERIFY(findClients("  ", online, seen).isEmpty());
    }

    void recordKeepsOneQueuedEntryPerNickname()
    {
        // every client update records a sighting: the queue must not grow with each one
        ClientDb db;
        QVERIFY(db.open(path()));
        for (int i = 0; i < 100; ++i)
            db.record({"U5=", "Ali", "S1", "One", t0.addSecs(i)});
        db.record({"U5=", "Ali", "S2", "Two", t0});
        QCOMPARE(db.pending(), 2);
        QVERIFY(db.flush());
        QCOMPARE(db.pending(), 0);
        const QList<NickRow> h = db.history("U5=");
        QCOMPARE(h.size(), 2);
        QCOMPARE(h.at(0).first, t0);
        QCOMPARE(h.at(0).last, t0.addSecs(99));
        QCOMPARE(db.lastSeen("U5=")->last, t0.addSecs(99));
        db.close();
    }

    void flushKeepsTheQueueWhileTheDatabaseIsBusy()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        {
            QSqlDatabase other = QSqlDatabase::addDatabase("QSQLITE", "test_clientdb_lock");
            other.setDatabaseName(path());
            QVERIFY(other.open());
            QSqlQuery lock(other);
            QVERIFY(lock.exec("BEGIN IMMEDIATE"));  // another writer holds the database
            db.record({"U6=", "Busy", "S1", "One", t0});
            QVERIFY(!db.flush());       // waits for the lock, then gives up…
            QCOMPARE(db.pending(), 1);  // …without losing the sighting
            QVERIFY(lock.exec("ROLLBACK"));
            lock.finish();
            other.close();
        }
        QSqlDatabase::removeDatabase("test_clientdb_lock");
        QVERIFY(db.flush());
        QCOMPARE(db.history("U6=").size(), 1);
        db.close();
    }

    void pruneDropsClientsNotSeenForLongButKeepsNotes()
    {
        const QDateTime now = QDateTime::currentDateTime();
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"U7=", "Gone", "S1", "One", now.addDays(-1100)});
        db.record({"U7=", "Gone2", "S1", "One", now.addDays(-900)});
        db.record({"U8=", "Noted", "S1", "One", now.addDays(-1100)});
        db.record({"U9=", "OldName", "S1", "One", now.addDays(-2000)});  // an old name of someone still around
        db.record({"U9=", "NewName", "S1", "One", now.addDays(-1)});
        QVERIFY(db.setNote("U8=", "keep me", {}));
        QCOMPARE(db.prune(now.addDays(-ClientDb::kRetentionDays)), 2);
        QVERIFY(db.history("U7=").isEmpty());
        QCOMPARE(db.history("U8=").size(), 1);  // a client with a note is kept forever
        QCOMPARE(db.history("U9=").size(), 2);  // a whole history goes, never part of it
        // step by step: one client per step, the cursor moves on
        db.record({"U7=", "Gone", "S1", "One", now.addDays(-1100)});
        QString cursor;
        int deleted = 0, steps = 0;
        while (db.pruneStep(now.addDays(-ClientDb::kRetentionDays), &cursor, 1, &deleted))
            ++steps;
        QCOMPARE(deleted, 1);
        QCOMPARE(steps, 3);  // U7, U8, U9 each filled a step; the fourth found nothing more
        db.close();
    }

    void noteAndTagsInOneQuery()
    {
        ClientDb db;
        QVERIFY(db.open(path()));
        QVERIFY(db.setNote("U10=", "hello", {"a", "b"}));
        const ClientNote n = db.noteAndTags("U10=");
        QCOMPARE(n.note, QString("hello"));
        QCOMPARE(n.tags, (QStringList{"a", "b"}));
        QVERIFY(db.noteAndTags("nobody").note.isEmpty());
        db.close();
    }

    void unreadableNoteIsNotAnEmptyOne()
    {
        // (an empty note in the window would be written over the real one)
        ClientDb db;
        QVERIFY(db.open(path()));
        bool ok = false;
        QVERIFY(db.noteAndTags("U10=", &ok).note.isEmpty());
        QVERIFY(ok);  // none
        {
            SqliteDb other("test");
            QVERIFY(other.open(path()));
            QVERIFY(other.exec("DROP TABLE notes"));
        }
        db.noteAndTags("U10=", &ok);
        QVERIFY(!ok);
        db.close();
        db.noteAndTags("U10=", &ok);
        QVERIFY(!ok);
    }

    void shutdownClosesDatabasesLeftOpen()
    {
        // a module whose shutdown failed: its connection is still closed and removed in ts3plugin_shutdown, never in a
        // static destructor at DLL unload
        ClientDb db;
        QVERIFY(db.open(path()));
        QVERIFY(db.isOpen());
        doa::Plugin::instance().shutdown();
        QVERIFY(!db.isOpen());
        for (const QString& c : QSqlDatabase::connectionNames())
            QVERIFY2(!c.startsWith(QLatin1String("doa_")), qPrintable(c));
    }

    void queuedSightingsAreMerged()
    {
        // the same client seen again before the flush: one row waits, with the latest time
        ClientDb db;
        QVERIFY(db.open(path()));
        db.record({"U5=", "Ali", "S1", "One", t0});
        db.record({"U5=", "Ali", "S1", "One", t0.addSecs(30)});
        db.record({"U5=", "Ali", "S1", "One", t0.addSecs(10)});
        QCOMPARE(db.pending(), 1);
        db.record({"U5=", "Ali2", "S1", "One", t0.addSecs(40)});  // a new nickname is a new row
        QCOMPARE(db.pending(), 2);
        db.flush();
        const QList<NickRow> h = db.history("U5=");
        QCOMPARE(h.size(), 2);
        QCOMPARE(h.at(1).first, t0);
        QCOMPARE(h.at(1).last, t0.addSecs(30));
        db.close();
    }

    void foldMatchesTurkishLetters()
    {
        QCOMPARE(searchFold(QString::fromUtf8("İZMİR")), searchFold(QString::fromUtf8("izmir")));
        QCOMPARE(searchFold(QString::fromUtf8("KIZIL")), searchFold(QString::fromUtf8("kızıl")));
    }
};
DOA_TEST(ClientDbTests)
#include "test_clientdb.moc"
