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

#include "core/chat_log_db.h"
#include "logic/chatlog/chat_export.h"
#include "logic/chatlog/chat_query.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using namespace doa;

namespace {
ChatEntry entry(const QDateTime& at, const QString& kind, const QString& from, const QString& text)
{
    ChatEntry e;
    e.at = at;
    e.serverUid = "S1";
    e.serverName = "Server One";
    e.channelName = "Lobby";
    e.kind = kind;
    e.fromNick = from;
    e.fromUid = from + "=";
    e.toNick = "Me";
    e.text = text;
    return e;
}
}  // namespace

class ChatLogTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    QString path() const { return dir_.filePath(QStringLiteral("chatlog.db")); }
    const QDateTime t0{QDate(2026, 11, 24), QTime(12, 0, 0)};

  private slots:
    void cleanup() { QFile::remove(path()); }

    void chatSearchEscapesLikeAndFts()
    {
        QCOMPARE(likeContains("100%_x\\"), QString("%100\\%\\_x\\\\%"));
        // every three-letter piece of a word becomes a quoted term; FTS operators and quotes are never syntax then
        QCOMPARE(trigramQuery("say \"hi\" near -x"), QString("\"say\" \"nea\" \"ear\""));
        QCOMPARE(trigramQuery("% _ \" ab"), QString());  // nothing an index could narrow: LIKE only

        ChatLogDb db;
        QVERIFY(db.open(path()));
        QVERIFY(db.hasFts());  // TeamSpeak's SQLite has FTS5: the FTS branch is the one under test, not the LIKE fallback
        db.add(entry(t0, "channel", "Ali", "it is 100%_x sure"));
        db.add(entry(t0.addSecs(1), "channel", "Ali", "it is 100 x sure"));
        db.add(entry(t0.addSecs(2), "channel", "Ali", QString::fromUtf8("İSTANBUL'a \"gidiyorum\" NEAR")));
        ChatQuery q;
        q.text = "100%_x";
        QCOMPARE(db.find(q, 100, 0).size(), 1);  // literal, not "100 x"
        q.text = QString::fromUtf8("istanbul");
        QCOMPARE(db.find(q, 100, 0).size(), 1);  // Turkish İ
        q.text = "\"gidiyorum\" NEAR";
        QCOMPARE(db.find(q, 100, 0).size(), 1);  // quotes and operators are text
        q.text = "' OR 1=1 --";
        QCOMPARE(db.find(q, 100, 0).size(), 0);
        db.close();
    }

    void chatQueryCombinesFilters()
    {
        ChatQuery q;
        q.serverUid = "S1";
        q.kind = "private";
        q.person = "Ali";
        q.text = "hello";
        q.from = QDate(2026, 11, 1);
        q.to = QDate(2026, 11, 2);
        const auto [where, binds] = buildChatWhere(q, false);
        QVERIFY(where.contains("server_uid = ?"));
        QVERIFY(where.contains("kind = ?"));
        QVERIFY(where.contains("at >= ?"));
        QVERIFY(where.contains("at < ?"));
        QCOMPARE(binds.size(), 9);
        QCOMPARE(binds.at(0).toString(), QString("S1"));
        QCOMPARE(binds.at(1).toString(), QString("private"));
        QCOMPARE(binds.at(2).toString(), QString("%ali%"));  // from
        QCOMPARE(binds.at(3).toString(), QString("%ali%"));  // to
        QCOMPARE(binds.at(4).toString(), QString("Ali"));    // or the exact UID
        QCOMPARE(binds.at(5).toString(), QString("Ali"));    // (of the sender or the receiver)
        QCOMPARE(binds.at(6).toString(), QString("%hello%"));
        QCOMPARE(binds.at(7).toLongLong(), QDateTime(QDate(2026, 11, 1), QTime(0, 0)).toMSecsSinceEpoch());
        QCOMPARE(binds.at(8).toLongLong(), QDateTime(QDate(2026, 11, 3), QTime(0, 0)).toMSecsSinceEpoch());  // "to" day included
        QVERIFY(buildChatWhere(ChatQuery{}, true).first.isEmpty());  // no filter: everything
    }

    void pruneKeepsNewestRows()
    {
        ChatLogDb db;
        QVERIFY(db.open(path()));
        for (int i = 0; i < 30; ++i)
            db.add(entry(QDateTime::currentDateTime().addDays(-i).addSecs(-60), "server", "A", QString::number(i)));  // i days and a minute ago
        QCOMPARE(db.prune(20, 0), 10);  // row limit
        QCOMPARE(db.count(), 20);
        QCOMPARE(db.prune(0, 10), 10);  // older than 10 days (rows 10..19)
        QCOMPARE(db.count(), 10);
        const QList<ChatEntry> left = db.find(ChatQuery{}, 100, 0);
        QCOMPARE(left.first().text, QString("0"));  // newest first
        QCOMPARE(db.prune(0, 0), 0);                // unlimited
        db.close();
        for (const QString& c : QSqlDatabase::connectionNames())
            QVERIFY(!c.startsWith(QLatin1String("doa_")));
    }

    void trigramsOfWords()
    {
        QCOMPARE(trigramDocument("istanbul'a gel"), QString("ist sta tan anb nbu bul gel"));
        QCOMPARE(trigramDocument("aaaa aaa"), QString("aaa"));  // distinct pieces once
        QCOMPARE(trigramDocument("ok :) 42"), QString());       // no word of three
        // characters outside the BMP count as one; an emoji ends a word
        QCOMPARE(trigramDocument(QString::fromUtf8("a😀bc 𝐀𝐁𝐂")), QString::fromUtf8("𝐀𝐁𝐂"));
    }

    void searchFindsInsideWords()
    {
        ChatLogDb db;
        QVERIFY(db.open(path()));
        QVERIFY(db.hasFts());
        db.add(entry(t0, "channel", "Ali", QString::fromUtf8("İSTANBUL'a \"gidiyorum\" yarın")));
        db.add(entry(t0.addSecs(1), "channel", "Ali", "nothing here"));
        ChatQuery q;
        for (const char* part : {"stanbul", "TANBU", "diyor", "ul'a", "arı", "a \"gid"}) {
            q.text = QString::fromUtf8(part);
            QCOMPARE(db.find(q, 100, 0).size(), 1);
        }
        q.text = "bulx";
        QCOMPARE(db.find(q, 100, 0).size(), 0);
        db.close();
    }

    void olderRowsJoinTheIndexInParts()
    {
        // a log written by an earlier version (word index chat_fts) or before the index existed
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "test_chatlog_old");
            raw.setDatabaseName(path());
            QVERIFY(raw.open());
            QSqlQuery q(raw);
            QVERIFY(q.exec("CREATE TABLE chat(id INTEGER PRIMARY KEY, at INTEGER NOT NULL, server_uid TEXT, server_name TEXT, channel TEXT, kind TEXT, "
                           "from_nick TEXT, from_uid TEXT, to_nick TEXT, text TEXT, mine INTEGER, text_fold TEXT, from_fold TEXT, to_fold TEXT, "
                           "channel_fold TEXT)"));
            QVERIFY(q.exec("CREATE VIRTUAL TABLE chat_fts USING fts5(text_fold)"));
            for (int i = 1; i <= 25; ++i) {
                q.prepare("INSERT INTO chat(at, server_uid, kind, from_nick, text, mine, text_fold) VALUES(?, 'S1', 'server', 'Old', ?, 0, ?)");
                q.addBindValue(t0.addSecs(i).toMSecsSinceEpoch());
                q.addBindValue(QString("message %1 about elephants").arg(i));
                q.addBindValue(QString("message %1 about elephants").arg(i));
                QVERIFY(q.exec());
            }
            q.finish();
            raw.close();
        }
        QSqlDatabase::removeDatabase("test_chatlog_old");

        ChatLogDb db;
        QVERIFY(db.open(path()));
        QVERIFY(!db.indexComplete());
        ChatQuery q;
        q.text = "lephant";
        QCOMPARE(db.find(q, 100, 0).size(), 25);  // found before they are indexed (the LIKE checks them)
        db.add(entry(t0.addSecs(100), "server", "New", "a new elephant"));  // logged while the index catches up
        QVERIFY(db.flush());
        int steps = 0;
        while (db.indexStep(10) > 0)
            ++steps;
        QVERIFY(steps >= 3);  // the old word index went, then 26 rows in parts of 10
        QVERIFY(db.indexComplete());
        QCOMPARE(db.find(q, 100, 0).size(), 26);
        db.add(entry(t0.addSecs(200), "server", "New", "another elephant"));
        QCOMPARE(db.find(q, 100, 0).size(), 27);
        db.close();

        // every row is in the index exactly once, and the old index is gone
        QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "test_chatlog_check");
        raw.setDatabaseName(path());
        QVERIFY(raw.open());
        {
            QSqlQuery c(raw);
            QVERIFY(c.exec("SELECT COUNT(*) FROM chat_tri WHERE chat_tri MATCH '\"pha\"'"));
            QVERIFY(c.next());
            QCOMPARE(c.value(0).toInt(), 27);
            QVERIFY(c.exec("SELECT COUNT(*) FROM sqlite_master WHERE name = 'chat_fts'"));
            QVERIFY(c.next());
            QCOMPARE(c.value(0).toInt(), 0);
        }
        raw.close();
        raw = QSqlDatabase();
        QSqlDatabase::removeDatabase("test_chatlog_check");
    }

    void anotherIndexVersionIsRebuilt()
    {
        // pruning tells the index each row's exact document: an index built by another trigramDocument is rebuilt
        {
            ChatLogDb db;
            QVERIFY(db.open(path()));
            db.add(entry(t0, "server", "A", "giraffe"));
            QVERIFY(db.flush());
            QVERIFY(db.indexComplete());
            db.close();
        }
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "test_chatlog_version");
            raw.setDatabaseName(path());
            QVERIFY(raw.open());
            QSqlQuery q(raw);
            QVERIFY(q.exec("UPDATE meta SET value = 99 WHERE key = 'tri_version'"));
            QCOMPARE(q.numRowsAffected(), 1);
            q.finish();
            raw.close();
        }
        QSqlDatabase::removeDatabase("test_chatlog_version");
        ChatLogDb db;
        QVERIFY(db.open(path()));
        QVERIFY(!db.indexComplete());
        while (db.indexStep(10) > 0) {
        }
        ChatQuery q;
        q.text = "iraff";
        QCOMPARE(db.find(q, 10, 0).size(), 1);
        QVERIFY(db.beginPrune(0, 0) == false);
        QCOMPARE(db.prune(1, 0), 0);  // one row, limit one
        db.close();
    }

    void pagesFollowTheLastRow()
    {
        ChatLogDb db;
        QVERIFY(db.open(path()));
        for (int i = 0; i < 10; ++i)  // pairs share a time: the id decides between them
            db.add(entry(t0.addSecs(i / 2), "server", "A", QString::number(i)));
        QStringList seen;
        const ChatEntry* last = nullptr;
        QList<ChatEntry> part;
        do {
            part = db.page(ChatQuery{}, 4, last);
            for (const ChatEntry& e : part)
                seen << e.text;
            if (!part.isEmpty())
                last = &part.last();
        } while (part.size() == 4);
        QCOMPARE(seen, (QStringList{"9", "8", "7", "6", "5", "4", "3", "2", "1", "0"}));
        ChatQuery oldest;
        oldest.oldestFirst = true;
        const QList<ChatEntry> first = db.page(oldest, 3);
        QCOMPARE(db.page(oldest, 3, &first.last()).first().text, QString("3"));
        db.close();
    }

    void pruneInPartsKeepsTheIndexRight()
    {
        ChatLogDb db;
        QVERIFY(db.open(path()));
        for (int i = 0; i < 250; ++i)
            db.add(entry(t0.addSecs(i), "server", "A", QString("row%1 zebra").arg(i)));
        QVERIFY(db.flush());
        QVERIFY(db.beginPrune(200, 0));
        int parts = 0, deleted = 0;
        for (int n; (n = db.pruneStep(7)) > 0; ++parts)
            deleted += n;
        QCOMPARE(deleted, 52);  // over the limit: down to 99% of it (198), so the next prune is not due at once
        QVERIFY(parts >= 8);
        QCOMPARE(db.count(), 198);
        ChatQuery q;
        q.text = "ebra";
        QCOMPARE(db.find(q, 1000, 0).size(), 198);
        q.text = "row51 ";
        QCOMPARE(db.find(q, 10, 0).size(), 0);  // pruned
        q.text = "row52 ";
        QCOMPARE(db.find(q, 10, 0).size(), 1);
        QVERIFY(!db.beginPrune(200, 0));  // under the limit now
        db.close();
    }

    void flushKeepsTheQueueWhileTheDatabaseIsBusy()
    {
        ChatLogDb db;
        QVERIFY(db.open(path()));
        {
            QSqlDatabase other = QSqlDatabase::addDatabase("QSQLITE", "test_chatlog_lock");
            other.setDatabaseName(path());
            QVERIFY(other.open());
            QSqlQuery lock(other);
            QVERIFY(lock.exec("BEGIN IMMEDIATE"));
            db.add(entry(t0, "private", "Ali", "kept"));
            QVERIFY(!db.flush());
            QCOMPARE(db.pending(), 1);
            QVERIFY(lock.exec("ROLLBACK"));
            lock.finish();
            other.close();
        }
        QSqlDatabase::removeDatabase("test_chatlog_lock");
        QVERIFY(db.flush());
        ChatQuery q;
        q.text = "kept";
        QCOMPARE(db.find(q, 10, 0).size(), 1);
        db.close();
    }

    void oneCopyOfAMessageBetweenMyTabs()
    {
        enum { Poke = 0, Private = 1, Channel = 2, Server = 3 };
        const auto copy = [](int kind, bool mine, bool fromMyOtherTab, bool primary, bool lowerInChannel) {
            return chatCopy(ChatCopyFacts{kind, mine, fromMyOtherTab, primary, lowerInChannel});
        };
        // a private message from my tab A to my tab B: A's echo is the copy, B's incoming one is not
        QCOMPARE(copy(Private, true, false, true, false), ChatCopy::Log);
        QCOMPARE(copy(Private, false, true, false, false), ChatCopy::Skip);
        // a poke has no echo: the poked tab's copy is written, as mine
        QCOMPARE(copy(Poke, false, true, false, false), ChatCopy::LogAsMine);
        // a channel message both of my tabs see: the lower tab writes it
        QCOMPARE(copy(Channel, false, false, true, false), ChatCopy::Log);
        QCOMPARE(copy(Channel, false, false, false, true), ChatCopy::Skip);
        QCOMPARE(copy(Channel, false, false, false, false), ChatCopy::Log);  // my other tab is in another channel
        // my channel message seen by my other tab in that channel
        QCOMPARE(copy(Channel, false, true, true, false), ChatCopy::Skip);
        // a server message: the primary tab; my own one: its echo only
        QCOMPARE(copy(Server, false, false, true, false), ChatCopy::Log);
        QCOMPARE(copy(Server, false, false, false, false), ChatCopy::Skip);
        QCOMPARE(copy(Server, true, false, false, false), ChatCopy::Log);
        QCOMPARE(copy(Server, false, true, true, false), ChatCopy::Skip);
        // someone else's private message or poke reaches one tab
        QCOMPARE(copy(Private, false, false, false, false), ChatCopy::Log);
        QCOMPARE(copy(Poke, false, false, false, false), ChatCopy::Log);
    }

    void exportInPartsMatchesTheWhole()
    {
        const QList<ChatEntry> all{entry(t0, "private", "A", "one"), entry(t0.addSecs(1), "private", "B", "two")};
        QCOMPARE(exportHtmlHeader() + exportHtmlRows(all.mid(0, 1)) + exportHtmlRows(all.mid(1)) + exportHtmlFooter(), exportHtml(all));
        QCOMPARE(exportText(all.mid(0, 1)) + exportText(all.mid(1)), exportText(all));
    }

    void exportHtmlEscapes()
    {
        const QList<ChatEntry> e{entry(t0, "private", "<Ali>", "a <b>&\"x\"")};
        const QString html = exportHtml(e);
        QVERIFY(html.contains("&lt;Ali&gt;"));
        QVERIFY(html.contains("a &lt;b&gt;&amp;&quot;x&quot;"));
        QVERIFY(!html.contains("<b>&"));
        const QString text = exportText(e);
        QVERIFY(text.contains("2026-11-24 12:00:00"));
        QVERIFY(text.contains("<Ali> -> Me: a <b>&\"x\""));
    }
};
DOA_TEST(ChatLogTests)
#include "test_chatlog.moc"
