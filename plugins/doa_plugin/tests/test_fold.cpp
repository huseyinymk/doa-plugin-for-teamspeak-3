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
#include "core/client_db.h"
#include "logic/chatlog/chat_query.h"
#include "logic/text_fold.h"
#include "logic/themes/palette.h"
#include "ui/target_picker.h"

#include <QLineEdit>
#include <QPointer>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

using namespace doa;

namespace {
const QChar kAcute(0x0301), kDotAbove(0x0307);
QString cafeDecomposed() { return QStringLiteral("Cafe") + kAcute; }

// Runs SQL on a database file the way an older DOA version left it (its own connection, removed afterwards).
void writeOldDatabase(const QString& path, const QStringList& statements)
{
    const QString name = QStringLiteral("test_old_db");
    {
        QSqlDatabase d = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        d.setDatabaseName(path);
        QVERIFY(d.open());
        QSqlQuery q(d);
        for (const QString& s : statements)
            QVERIFY2(q.exec(s), qPrintable(s));
        d.close();
    }
    QSqlDatabase::removeDatabase(name);
}
QString sqlText(const QString& s) { return QLatin1Char('\'') + QString(s).replace(QLatin1Char('\''), QStringLiteral("''")) + QLatin1Char('\''); }

class OneChannelSource : public IPickerSource {
  public:
    QList<ClientInfo> list;
    bool connected(uint64) override { return true; }
    anyID me(uint64) override { return 1; }
    QList<ChannelInfo> channels(uint64) override { return {{10, 0, "Lobby", false, true, 0}}; }
    QList<ClientInfo> clients(uint64) override { return list; }
    bool isTrusted(uint64, const ClientInfo&) override { return false; }
    std::function<bool(const ClientInfo&)> myClients(uint64) override
    {
        return [](const ClientInfo&) { return false; };
    }
    void subscribeAll(uint64, std::function<void()> done) override { done(); }
    void notify(uint64, const QString&) override {}
};

ClientInfo nick(anyID id, const QString& name)
{
    ClientInfo c;
    c.id = id;
    c.nickname = name;
    c.uid = QStringLiteral("U%1=").arg(id);
    c.channel = 10;
    return c;
}

int shownClients(QTreeWidget* tree)
{
    int n = 0;
    for (int i = 0; i < tree->topLevelItemCount(); ++i)
        n += tree->topLevelItem(i)->childCount();
    return n;
}
}  // namespace

// Search folding: Unicode NFC first, then case and Turkish İ/ı; stored folds of older databases are
// folded again once.
class FoldTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;

  private slots:
    void foldNormalisesToNfc()
    {
        // "é" sent as e + combining acute (decomposed, e.g. from macOS or a phone keyboard) is the same letter
        QCOMPARE(searchFold(cafeDecomposed()), searchFold(QString::fromUtf8("Café")));
        QVERIFY(searchFold(QString::fromUtf8("Le CAFÉ du coin")).contains(searchFold(cafeDecomposed())));
        // Hangul syllable written as jamo
        QCOMPARE(searchFold(QString::fromUtf8("\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB")), searchFold(QString::fromUtf8("한")));
    }

    void foldKeepsDotsThatAreNotTheTurkishI()
    {
        // only the dot of İ (I + U+0307) is dropped: ż (z + U+0307) keeps it
        QCOMPARE(searchFold(QStringLiteral("z") + kDotAbove), searchFold(QString::fromUtf8("ż")));
        QVERIFY(searchFold(QString::fromUtf8("ż")) != searchFold(QStringLiteral("z")));
        QVERIFY(searchFold(QStringLiteral("Z") + kDotAbove) != QStringLiteral("z"));
    }

    void foldTurkishIStillMatches()
    {
        const QString i = QStringLiteral("i");
        for (const QString& s : {QStringLiteral("I") + kDotAbove, i + kDotAbove, QString(QChar(0x0130)), QStringLiteral("I"), QString(QChar(0x0131)), i})
            QCOMPARE(searchFold(s), i);
        QCOMPARE(searchFold(QString::fromUtf8("İZMİR")), searchFold(QString::fromUtf8("izmir")));
        QCOMPARE(searchFold(QString::fromUtf8("İZMİR").toLower()), searchFold(QString::fromUtf8("izmir")));  // "i̇zmi̇r"
        QCOMPARE(searchFold(QString::fromUtf8("KIZIL")), searchFold(QString::fromUtf8("kızıl")));
        QCOMPARE(searchFold(QString()), QString());
        QCOMPARE(searchFold(QStringLiteral("Plain ASCII 123")), QStringLiteral("plain ascii 123"));
    }

    void presetNamesCompareFolded()
    {
        QList<ThemePreset> all = builtInPresets();
        all << duplicatePreset(all.at(1), QString::fromUtf8("İstanbul"), "u1");
        all << duplicatePreset(all.at(1), QString::fromUtf8("Café"), "u2");
        QVERIFY(!presetNameFree(all, QStringLiteral("ISTANBUL"), QString()));  // the same name to a Turkish reader
        QVERIFY(!presetNameFree(all, cafeDecomposed(), QString()));
        QCOMPARE(uniquePresetName(all, QStringLiteral("istanbul")), QStringLiteral("istanbul 2"));
    }

    void pickerSearchIsFolded()
    {
        OneChannelSource src;
        src.list = {nick(2, QString::fromUtf8("İSMAİL")), nick(3, cafeDecomposed()), nick(4, QStringLiteral("Bob"))};
        PickerOptions o;
        o.title = QStringLiteral("Poke All Clients");
        o.actionButtonText = QStringLiteral("Poke %1 Clients");
        o.everyone = true;
        QPointer<TargetPicker> p = TargetPicker::open(&src, 5, o, [](const PickerResult&) {});
        QVERIFY(p);
        auto* search = p->findChild<QLineEdit*>(QStringLiteral("search"));
        auto* tree = p->findChild<QTreeWidget*>();
        QVERIFY(search && tree);
        QCOMPARE(shownClients(tree), 3);
        search->setText(QStringLiteral("ismail"));
        QCOMPARE(shownClients(tree), 1);
        search->setText(QString::fromUtf8("CAFÉ"));
        QCOMPARE(shownClients(tree), 1);
        search->setText(QStringLiteral("bo"));
        QCOMPARE(shownClients(tree), 1);
        p->close();
    }

    void clientDatabaseRefoldsOldRows()
    {
        // an older clients.db: a decomposed nickname with the fold of that time (no NFC)
        const QString path = dir_.filePath(QStringLiteral("clients-old.db"));
        writeOldDatabase(path, {QStringLiteral("CREATE TABLE nicks(uid TEXT NOT NULL, nickname TEXT NOT NULL, name_fold TEXT NOT NULL, server_uid TEXT NOT NULL, "
                                               "server_name TEXT, first_seen INTEGER NOT NULL, last_seen INTEGER NOT NULL, PRIMARY KEY(uid, nickname, server_uid))"),
                                QStringLiteral("INSERT INTO nicks VALUES('U1=', %1, %2, 'S1', 'One', 1, 2)").arg(sqlText(cafeDecomposed()), sqlText(QStringLiteral("cafe") + kAcute)),
                                QStringLiteral("INSERT INTO nicks VALUES('U2=', 'Plain', 'plain', 'S1', 'One', 1, 2)"),
                                QStringLiteral("PRAGMA user_version=1")});
        ClientDb db;
        QVERIFY(db.open(path));
        QCOMPARE(db.search(QString::fromUtf8("café"), 10).size(), 1);
        QCOMPARE(db.search(QStringLiteral("plain"), 10).size(), 1);
        db.close();
        ClientDb again;  // once: the second open finds nothing to do and still finds the row
        QVERIFY(again.open(path));
        QCOMPARE(again.search(QString::fromUtf8("CAFÉ"), 10).size(), 1);
        again.close();
    }

    void chatLogRefoldsOldRows()
    {
        const QString path = dir_.filePath(QStringLiteral("chat-old.db"));
        const QString text = cafeDecomposed() + QStringLiteral(" tonight");
        const QString oldFold = QStringLiteral("cafe") + kAcute + QStringLiteral(" tonight");
        writeOldDatabase(path, {QStringLiteral("CREATE TABLE chat(id INTEGER PRIMARY KEY, at INTEGER NOT NULL, server_uid TEXT, server_name TEXT, "
                                               "channel TEXT, kind TEXT, from_nick TEXT, from_uid TEXT, to_nick TEXT, text TEXT, mine INTEGER, "
                                               "text_fold TEXT, from_fold TEXT, to_fold TEXT, channel_fold TEXT)"),
                                QStringLiteral("CREATE VIRTUAL TABLE chat_fts USING fts5(text_fold)"),
                                QStringLiteral("INSERT INTO chat VALUES(1, 1000, 'S1', 'One', 'Lobby', 'channel', %1, 'U1=', 'Me', %2, 0, %3, %4, 'me', 'lobby')")
                                    .arg(sqlText(cafeDecomposed()), sqlText(text), sqlText(oldFold), sqlText(QStringLiteral("cafe") + kAcute)),
                                QStringLiteral("INSERT INTO chat_fts(rowid, text_fold) VALUES(1, %1)").arg(sqlText(oldFold)),
                                QStringLiteral("PRAGMA user_version=1")});
        ChatLogDb db;
        QVERIFY(db.open(path));
        QVERIFY(db.hasFts());
        ChatQuery q;
        q.text = QString::fromUtf8("café");
        QCOMPARE(db.find(q, 10, 0).size(), 1);  // the FTS index and the LIKE check both see the new fold
        q.text = QString::fromUtf8("CAFÉ TONIGHT");
        QCOMPARE(db.find(q, 10, 0).size(), 1);
        q.text.clear();
        q.person = QString::fromUtf8("café");
        QCOMPARE(db.find(q, 10, 0).size(), 1);  // from_fold too
        db.close();
    }

    void newDatabasesAreNotScannedAgain()
    {
        const QString path = dir_.filePath(QStringLiteral("chat-new.db"));
        {
            ChatLogDb db;
            QVERIFY(db.open(path));
            db.close();
        }
        // a row with an outdated fold written after the version was recorded is left alone (no rescan on every open)
        writeOldDatabase(path, {QStringLiteral("INSERT INTO chat(at, text, text_fold) VALUES(1, %1, 'stale')").arg(sqlText(QString::fromUtf8("É")))});
        ChatLogDb db;
        QVERIFY(db.open(path));
        db.close();
        const QString name = QStringLiteral("test_check_db");
        QString fold;
        {
            QSqlDatabase d = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            d.setDatabaseName(path);
            QVERIFY(d.open());
            QSqlQuery q(d);
            QVERIFY(q.exec(QStringLiteral("SELECT text_fold FROM chat")) && q.next());
            fold = q.value(0).toString();
            d.close();
        }
        QSqlDatabase::removeDatabase(name);
        QCOMPARE(fold, QStringLiteral("stale"));
    }

    void refoldRebuildsTheTrigramIndex()
    {
        // The trigram index (contentless) holds documents built from the old folds. It forgets a row only when given
        // that exact document again, so after a refold it is built anew instead of keeping stale entries.
        const QString path = dir_.filePath(QStringLiteral("chat-tri.db"));
        const QString oldFold = QStringLiteral("cafe") + kAcute;
        writeOldDatabase(path, {QStringLiteral("CREATE TABLE chat(id INTEGER PRIMARY KEY, at INTEGER NOT NULL, server_uid TEXT, server_name TEXT, "
                                               "channel TEXT, kind TEXT, from_nick TEXT, from_uid TEXT, to_nick TEXT, text TEXT, mine INTEGER, "
                                               "text_fold TEXT, from_fold TEXT, to_fold TEXT, channel_fold TEXT)"),
                                QStringLiteral("CREATE VIRTUAL TABLE chat_tri USING fts5(g, content='', detail=none)"),
                                QStringLiteral("CREATE TABLE meta(key TEXT PRIMARY KEY, value INTEGER)"),
                                QStringLiteral("INSERT INTO chat VALUES(1, 1000, 'S1', 'One', 'Lobby', 'channel', 'me', 'U1=', '', %1, 0, %2, 'me', '', 'lobby')")
                                    .arg(sqlText(cafeDecomposed()), sqlText(oldFold)),
                                QStringLiteral("INSERT INTO chat_tri(rowid, g) VALUES(1, %1)").arg(sqlText(trigramDocument(oldFold))),
                                QStringLiteral("INSERT INTO meta VALUES('tri_version', 1)"), QStringLiteral("INSERT INTO meta VALUES('tri_indexed_to', 1)"),
                                QStringLiteral("PRAGMA user_version=2")});
        {
            ChatLogDb db;
            QVERIFY(db.open(path));
            QVERIFY(db.hasFts());
            ChatQuery q;
            q.text = QString::fromUtf8("café");
            QCOMPARE(db.find(q, 10, 0).size(), 1);
            db.close();
        }
        const QString name = QStringLiteral("test_tri_db");
        qint64 indexedTo = -1, docs = -1;
        {
            QSqlDatabase d = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            d.setDatabaseName(path);
            QVERIFY(d.open());
            QSqlQuery q(d);
            QVERIFY(q.exec(QStringLiteral("SELECT value FROM meta WHERE key = 'tri_indexed_to'")) && q.next());
            indexedTo = q.value(0).toLongLong();
            QVERIFY(q.exec(QStringLiteral("SELECT COUNT(*) FROM chat_tri")) && q.next());
            docs = q.value(0).toLongLong();
            d.close();
        }
        QSqlDatabase::removeDatabase(name);
        QCOMPARE(indexedTo, qint64(0));  // indexed again from the first row, with the new folds
        QCOMPARE(docs, qint64(0));
    }
};
DOA_TEST(FoldTests)
#include "test_fold.moc"
