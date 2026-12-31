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

#include "core/hub.h"
#include "core/json_file.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "core/sqlite_db.h"
#include "logic/chatlog/chat_export.h"
#include "logic/i18n.h"
#include "modules/tools/chat_logger.h"
#include "modules/tools/client_database.h"
#include "modules/tools/connection_history.h"
#include "ui/chat_log_window.h"
#include "ui/client_notes_window.h"
#include "ui/settings_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>

#include <windows.h>

using namespace doa;

namespace {
char* dup(const QByteArray& s)
{
    auto* p = static_cast<char*>(std::malloc(static_cast<size_t>(s.size()) + 1));
    std::memcpy(p, s.constData(), static_cast<size_t>(s.size()) + 1);
    return p;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t flag, char** out)
{
    *out = dup(flag == VIRTUALSERVER_UNIQUE_IDENTIFIER ? "S1=" : "Server One");
    return ERROR_ok;
}
QByteArray g_uidOfClient5;  // when it is not "U5="
unsigned fakeClientString(uint64, anyID id, size_t flag, char** out)
{
    if (id == 5 && flag == CLIENT_UNIQUE_IDENTIFIER && !g_uidOfClient5.isEmpty()) {
        *out = dup(g_uidOfClient5);
        return ERROR_ok;
    }
    *out = dup((flag == CLIENT_UNIQUE_IDENTIFIER ? "U" : "Nick") + QByteArray::number(id) + (flag == CLIENT_UNIQUE_IDENTIFIER ? "=" : ""));
    return ERROR_ok;
}
unsigned fakeClientInt(uint64, anyID, size_t, int* out)
{
    *out = 0;
    return ERROR_ok;
}

// TeamSpeak's functions and a data folder for the modules that keep a database.
struct Data {
    QTemporaryDir dir;
    Data()
    {
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.getServerVariableAsString = fakeServerString;
        f.getClientVariableAsString = fakeClientString;
        f.getClientVariableAsInt = fakeClientInt;
        Plugin::instance().setFunctions(f);
        Plugin::instance().openData(dir.path());
    }
    ~Data()
    {
        SettingsWindow::unregisterPage(QStringLiteral("chatlog"));
        Plugin::instance().closeData();
        Plugin::instance().setFunctions(TS3Functions{});
    }
    QString path(const char* name) const { return dir.filePath(QString::fromLatin1(name)); }
};

// What "Restore Settings…" does: the stored settings are replaced and everybody is told.
void restoreChatLogSettings(const QJsonObject& chatLog)
{
    Plugin::instance().settings().setGlobal({{QStringLiteral("chatLog"), chatLog}});
    emit Hub::instance().protectionSettingsChanged();
}

ChatMessage serverMessage(const QString& text)
{
    ChatMessage m;
    m.kind = ChatMessage::Server;
    m.sch = 1;
    m.from = 5;
    m.fromName = QStringLiteral("Ali");
    m.text = text;
    return m;
}

QWidget* chatLogWindow()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String("doa_chat_log"))
            return w;
    return nullptr;
}

QByteArray content(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
}  // namespace

// The modules around the two databases: Chat Logger (and its window), Client Database.
class DbModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void cleanup() { setLanguage("en"); }  // also after a test that failed

    void chatLoggerFollowsRestoredSettings()
    {
        Data data;
        ChatLoggerModule m;
        m.init();
        QVERIFY(ChatLoggerModule::db());
        for (int i = 0; i < 30; ++i)
            m.onChatMessage(serverMessage(QString::number(i)));
        QCOMPARE(ChatLoggerModule::db()->count(), 30);
        restoreChatLogSettings({{"enabled", false}});
        m.onChatMessage(serverMessage("not to be logged"));
        QCOMPARE(ChatLoggerModule::db()->count(), 30);
        restoreChatLogSettings({{"enabled", true}, {"maxRows", 10}});  // a lower limit applies now, not in an hour
        QTRY_COMPARE(ChatLoggerModule::db()->count(), 10);
        m.onChatMessage(serverMessage("logged again"));
        QCOMPARE(ChatLoggerModule::db()->count(), 11);
        m.shutdown();
        QVERIFY(!ChatLoggerModule::db());
    }

    void blockedMessagesAreStoredInEnglish()
    {
        // the log outlives a change of the language: searching for "[blocked]" has to find every row
        Data data;
        ChatLoggerModule m;
        m.init();
        ChatMessage msg = serverMessage("buy gold");
        msg.blocked = true;
        setLanguage("ar");
        m.onChatMessage(msg);
        const QList<ChatEntry> rows = ChatLoggerModule::db()->find({}, 10, 0);
        QCOMPARE(rows.size(), 1);
        QCOMPARE(rows.first().text, QString("[blocked] buy gold"));
        QCOMPARE(chatText(rows.first().text), withoutDirectionMarks(i18n("[blocked] %1")).arg("buy gold"));  // translated when shown
        const QString file = exportText(rows) + exportHtml(rows);
        QCOMPARE(withoutDirectionMarks(file), file);
        QVERIFY(chatText(rows.first().text) != rows.first().text);
        setLanguage("en");
        m.shutdown();
    }

    void lastSeenOfADisabledClientDatabaseStays()
    {
        Data data;
        const auto lastSeenAfterShutdown = [&](bool disabled) {
            ClientDatabaseModule m;
            m.init();
            ClientMoveEvent joined;
            joined.sch = 1;
            joined.clientId = disabled ? 7 : 5;
            joined.newChannel = 10;
            m.onClientMove(joined);
            const QString uid = disabled ? QStringLiteral("U7=") : QStringLiteral("U5=");
            const QDateTime seen = ClientDatabaseModule::db()->lastSeen(uid)->last;
            QTest::qWait(30);
            if (disabled)
                m.setDisabledByGuard("boom");  // from here on it would not notice that the client leaves
            m.shutdown();
            ClientDb db;
            if (!db.open(data.path("clients.db")) || !db.lastSeen(uid))
                return qint64(-1);
            const qint64 later = seen.msecsTo(db.lastSeen(uid)->last);
            db.close();
            return later;
        };
        QVERIFY(lastSeenAfterShutdown(false) >= 20);  // still here when TeamSpeak exits: seen until now
        QCOMPARE(lastSeenAfterShutdown(true), qint64(0));
    }

    void whoGoesOutOfViewWasSeenUntilThen()
    {
        Data data;
        ClientDatabaseModule m;
        m.init();
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 5;
        ev.newChannel = 10;
        m.onClientMove(ev);  // connected
        ev.oldChannel = 10;
        ev.newChannel = 99;
        ev.visibility = LEAVE_VISIBILITY;
        m.onClientMove(ev);  // into a channel I am not subscribed to: they may leave the server there unseen
        const QDateTime seen = ClientDatabaseModule::db()->lastSeen("U5=")->last;
        QTest::qWait(60);
        // the same client ID comes into view again: maybe somebody else by now, so they are looked at anew
        g_uidOfClient5 = "OTHER=";
        ev.oldChannel = 99;
        ev.newChannel = 10;
        ev.visibility = ENTER_VISIBILITY;
        m.onClientMove(ev);
        QVERIFY(ClientDatabaseModule::db()->lastSeen("OTHER="));
        m.shutdown();
        g_uidOfClient5.clear();
        ClientDb db;
        QVERIFY(db.open(data.path("clients.db")));
        QCOMPARE(db.lastSeen("U5=")->last, seen);
        db.close();
    }

    void whoIsStillHereIsSeenNow()
    {
        // "Last seen" of a friend who sits in my channel is now, not the time they came
        Data data;
        ClientDatabaseModule m;
        m.init();
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 5;
        ev.newChannel = 10;
        m.onClientMove(ev);
        const QDateTime joined = ClientDatabaseModule::db()->lastSeen("U5=")->last;
        QTest::qWait(60);
        ClientDatabaseModule::recordEveryoneHere();
        QVERIFY(joined.msecsTo(ClientDatabaseModule::db()->lastSeen("U5=")->last) >= 50);
        m.shutdown();
        ClientDatabaseModule::recordEveryoneHere();  // (nothing to do any more)
    }

    void sleepingIsNotSeeing()
    {
        // the PC sleeps with TeamSpeak connected; the lost connection is noticed only after it woke up
        Data data;
        ClientDatabaseModule m;
        m.init();
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 5;
        ev.newChannel = 10;
        m.onClientMove(ev);
        const QDateTime joined = ClientDatabaseModule::db()->lastSeen("U5=")->last;
        QTest::qWait(60);
        m.noteTime(QDateTime::currentDateTime().addSecs(9 * 3600));  // the first tick after waking up
        m.onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
        QVERIFY2(joined.msecsTo(ClientDatabaseModule::db()->lastSeen("U5=")->last) < 50, "seen when the PC woke up");
        m.shutdown();
    }

    void theFirstEventAfterSleepingIsNotSeeing()
    {
        // the same, but the lost connection (or the end of TeamSpeak) is dealt with before the first tick
        for (const bool quits : {false, true}) {
            Data data;
            ClientDatabaseModule m;
            m.init();
            ClientMoveEvent ev;
            ev.sch = 1;
            ev.clientId = 5;
            ev.newChannel = 10;
            m.onClientMove(ev);
            const QDateTime joined = ClientDatabaseModule::db()->lastSeen("U5=")->last;
            QTest::qWait(60);
            m.noteTime(QDateTime::currentDateTime().addSecs(-9 * 3600));  // the last tick before the PC went to sleep
            if (quits)
                ClientDatabaseModule::recordEveryoneHere();
            else
                m.onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
            QVERIFY2(joined.msecsTo(ClientDatabaseModule::db()->lastSeen("U5=")->last) < 50, "seen when the PC woke up");
            m.shutdown();
        }
    }

    void aHigherLimitStopsADeletionThatIsRunning()
    {
        Data data;
        ChatLoggerModule m;
        m.init();
        for (int i = 0; i < 2000; ++i)
            m.onChatMessage(serverMessage(QString::number(i)));
        QCOMPARE(ChatLoggerModule::db()->count(), 2000);
        restoreChatLogSettings({{"enabled", true}, {"maxRows", 10}});  // a typing mistake...
        QTRY_VERIFY(ChatLoggerModule::db()->count() < 2000);
        restoreChatLogSettings({{"enabled", true}, {"maxRows", 100000}});  // ...noticed at once
        const auto left = ChatLoggerModule::db()->count();
        QVERIFY2(left > 100, qPrintable(QString::number(left)));
        QTest::qWait(300);
        QCOMPARE(ChatLoggerModule::db()->count(), left);
        m.shutdown();
    }

    void chatLogWindowSaysWhatLoadMoreShows()
    {
        Data data;
        ChatLoggerModule m;
        m.init();
        for (int i = 0; i < 501; ++i) {
            ChatEntry e;
            e.at = QDateTime::currentDateTime().addSecs(i - 1000);
            e.serverUid = QStringLiteral("S1=");
            e.kind = QStringLiteral("private");
            e.text = QString::number(i);
            ChatLoggerModule::db()->add(e);
        }
        ChatLogWindow::open();
        QWidget* w = chatLogWindow();
        QVERIFY(w);
        auto* status = w->findChild<QLabel*>("status");
        QCOMPARE(status->text(), QString("500 message(s) shown; Load More shows older ones."));
        w->findChild<QCheckBox*>("conversation")->setChecked(true);  // oldest first
        QTRY_COMPARE(status->text(), QString("500 message(s) shown; Load More shows newer ones."));
        w->findChild<QPushButton*>("loadMore")->click();
        QCOMPARE(status->text(), QString("501 message(s) shown."));
        delete w;
        m.shutdown();
    }

    void nicknameInTheNotesWindowIsNoMarkup()
    {
        // a label shows a text with a tag as HTML; a picture in it would be loaded from wherever the name says
        Data data;
        ClientDatabaseModule m;
        m.init();
        ClientNotesWindow::openUid(QStringLiteral("U1="), QStringLiteral("<img src=//x/y>"));
        QWidget* w = nullptr;
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_client_notes"))
                w = t;
        QVERIFY(w);
        int labels = 0;
        for (const QLabel* l : w->findChildren<QLabel*>())
            if (l->text().contains(QLatin1String("<img"))) {
                ++labels;
                QCOMPARE(l->textFormat(), Qt::PlainText);
            }
        QCOMPARE(labels, 1);
        delete w;
        m.shutdown();
    }

    void conversationByUniqueIdHasBothSides()
    {
        // somebody who changes names is found by their unique ID: also what I wrote to them
        Data data;
        ChatLoggerModule m;
        m.init();
        ChatMessage in = serverMessage("hello");
        in.kind = ChatMessage::Private;
        in.fromUid = Plugin::instance().state().uid(1, 5);
        m.onChatMessage(in);
        ChatMessage out = serverMessage("my answer");
        out.kind = ChatMessage::Private;
        out.from = 1;
        out.fromName = "Me";
        out.fromUid = "ME=";
        out.to = 5;  // (fakeClientString says who that is)
        out.mine = true;
        m.onChatMessage(out);
        ChatQuery q;
        q.kind = "private";
        q.person = Plugin::instance().state().uid(1, 5);
        QVERIFY(!q.person.isEmpty());
        const QList<ChatEntry> found = ChatLoggerModule::db()->find(q, 10, 0);
        QCOMPARE(found.size(), 2);
        QCOMPARE(found.first().text, QString("my answer"));  // newest first
        m.shutdown();
    }

    void unreadableSettingsDeleteNoMessages()
    {
        // "Unlimited" could not be read: the default limit must not delete what is above it
        QTemporaryDir dir;
        QVERIFY(QDir().mkpath(dir.filePath("global.json")));
        Data data;
        Plugin::instance().closeData();
        Plugin::instance().openData(dir.path());
        ChatLoggerModule m;
        m.init();
        {
            SqliteDb other("test");
            QVERIFY(other.open(dir.filePath("chatlog.db")));
            QVERIFY(other.exec("WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 1000100) INSERT INTO chat(at) SELECT i FROM n"));
        }
        for (QTimer* t : m.findChildren<QTimer*>())
            if (t->isSingleShot() && t->isActive())
                t->start(0);  // the first look, 10 s after the start
        QTest::qWait(50);
        QVERIFY(!ChatLoggerModule::db()->pruning());
        QCOMPARE(ChatLoggerModule::db()->count(), 1000100);
        m.shutdown();
    }

    void damagedSettingsDeleteNoMessagesLater()
    {
        // the damaged file was set aside, so the next start finds good settings, without the user's "unlimited"
        QTemporaryDir dir;
        QFile f(dir.filePath("global.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ \"chatLog\": { \"maxRows\": 0 ");
        f.close();
        Data data;
        for (int start = 1; start <= 2; ++start) {
            Plugin::instance().closeData();
            Plugin::instance().openData(dir.path());
            QCOMPARE(Plugin::instance().settings().globalRead(), start == 2);
            ChatLoggerModule m;
            m.init();
            QCOMPARE(ChatLogConfig::load().maxRows, 0);
            QCOMPARE(ChatLogConfig::load().maxDays, 0);
            m.shutdown();
        }
    }

    void twoProcessesKeepOneConnectionHistory()
    {
        Data data;
        const auto entry = [](const QString& host) {
            HistoryEntry e;
            e.key = host;
            e.typedHost = host;
            e.typedPort = 9987;
            e.last = QDateTime::currentDateTime();
            return e;
        };
        ConnectionHistoryModule::change([&](HistoryStore& s) { s.recordConnect(entry("one")); });
        {  // the other TeamSpeak
            JsonFile file(data.path("connection_history.json"), JsonFile::Root::Array);
            HistoryStore theirs = HistoryStore::fromJson(file.load().array());
            theirs.recordConnect(entry("two"));
            QVERIFY(file.save(QJsonDocument(theirs.toJson()), QJsonDocument::Indented));
        }
        ConnectionHistoryModule::change([&](HistoryStore& s) { s.recordConnect(entry("three")); });
        JsonFile file(data.path("connection_history.json"), JsonFile::Root::Array);
        QCOMPARE(HistoryStore::fromJson(file.load().array()).entries().size(), 3);

        // theirs cannot be read at the moment (a virus scanner holds it): nothing is written over it, and my connection
        // is not forgotten
        const QString path = data.path("connection_history.json");
        HistoryStore theirs = HistoryStore::fromJson(file.load().array());
        theirs.recordConnect(entry("four"));
        QVERIFY(file.save(QJsonDocument(theirs.toJson()), QJsonDocument::Compact));
        const QByteArray written = content(path);
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        ConnectionHistoryModule::change([&](HistoryStore& s) { s.recordConnect(entry("five")); });
        CloseHandle(held);
        QCOMPARE(content(path), written);
        ConnectionHistoryModule::change([&](HistoryStore& s) { s.recordConnect(entry("six")); });
        QStringList hosts;
        for (const HistoryEntry& e : HistoryStore::fromJson(file.load().array()).entries())
            hosts << e.typedHost;
        hosts.sort();
        QCOMPARE(hosts, (QStringList{"five", "four", "one", "six", "three", "two"}));

        // nothing changes any more after a try that failed: written when TeamSpeak closes
        held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(path).utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        ConnectionHistoryModule::change([=](HistoryStore& s) { s.recordConnect(entry("seven")); });
        CloseHandle(held);
        QVERIFY(!content(path).contains("seven"));
        ConnectionHistoryModule().shutdown();
        QVERIFY(content(path).contains("seven"));
    }

    void unreadableNoteOpensNoWindow()
    {
        Data data;
        ClientDatabaseModule m;
        m.init();
        {
            SqliteDb other("test");
            QVERIFY(other.open(data.path("clients.db")));
            QVERIFY(other.exec("DROP TABLE notes"));
        }
        ClientNotesWindow::openUid(QStringLiteral("U1="), QStringLiteral("Guest"));
        for (QWidget* t : QApplication::topLevelWidgets())
            QVERIFY(t->objectName() != QLatin1String("doa_client_notes"));
        m.shutdown();
    }

    void exportAsksBeforeReplacingAFile()
    {
        Data data;
        ChatLoggerModule m;
        m.init();
        m.onChatMessage(serverMessage("hello export"));
        ChatLogWindow::open();
        QWidget* w = chatLogWindow();
        QVERIFY(w);
        w->findChild<QLineEdit*>("exportPath")->setText(data.path("log"));
        auto* exportTxt = w->findChild<QPushButton*>("exportTxt");
        const QString file = data.path("log.txt");
        exportTxt->click();  // a new file: no question
        QTRY_VERIFY(content(file).contains("hello export"));
        QVERIFY(!w->findChild<QDialog*>("doa_question"));

        const auto writeOther = [&] {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("another export");
        };
        writeOther();
        exportTxt->click();
        QPointer<QDialog> ask = w->findChild<QDialog*>("doa_question");
        QVERIFY(ask);
        ask->findChild<QPushButton*>("no")->click();
        QTest::qWait(50);
        QCOMPARE(content(file), QByteArray("another export"));
        QTRY_VERIFY(!ask);
        QVERIFY(exportTxt->isEnabled());
        exportTxt->click();
        ask = w->findChild<QDialog*>("doa_question");
        QVERIFY(ask);
        ask->findChild<QPushButton*>("yes")->click();
        QTRY_VERIFY(content(file).contains("hello export"));
        delete w;
        m.shutdown();
    }
    void exportOfAnUnreadableLogReplacesNothing()
    {
        Data data;
        ChatLoggerModule m;
        m.init();
        m.onChatMessage(serverMessage("hello export"));
        ChatLogWindow::open();
        QWidget* w = chatLogWindow();
        QVERIFY(w);
        auto* status = w->findChild<QLabel*>("status");
        w->findChild<QLineEdit*>("exportPath")->setText(data.path("log"));
        w->findChild<QPushButton*>("exportTxt")->click();
        QTRY_VERIFY(content(data.path("log.txt")).contains("hello export"));
        {  // the log cannot be read any more (damaged file, failing disk)
            QSqlDatabase other = QSqlDatabase::addDatabase("QSQLITE", "test_unreadable_log");
            other.setDatabaseName(data.path("chatlog.db"));
            QVERIFY(other.open());
            QVERIFY(QSqlQuery(other).exec("ALTER TABLE chat RENAME TO gone"));
            other.close();
        }
        QSqlDatabase::removeDatabase("test_unreadable_log");
        w->findChild<QPushButton*>("exportTxt")->click();
        QPointer<QDialog> ask = w->findChild<QDialog*>("doa_question");
        QVERIFY(ask);
        ask->findChild<QPushButton*>("yes")->click();
        QTRY_VERIFY(w->findChild<QPushButton*>("exportTxt")->isEnabled() && !ask);
        QTRY_VERIFY2(status->text().contains("could not be read"), qPrintable(status->text()));
        QVERIFY(content(data.path("log.txt")).contains("hello export"));  // the good export is still there
        // the window says so too, instead of "0 message(s) shown"
        status->clear();
        w->findChild<QCheckBox*>("conversation")->setChecked(true);
        QTRY_VERIFY2(status->text().contains("could not be read"), qPrintable(status->text()));
        delete w;
        m.shutdown();
    }

    void nicknameInClientNotesIsNoMarkup()
    {
        Data data;
        ClientDatabaseModule m;
        m.init();
        ClientNotesWindow::openUid(QStringLiteral("U1="), QStringLiteral("<img src=//a.bc/x>"));
        QWidget* w = nullptr;
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_client_notes"))
                w = t;
        QVERIFY(w);
        QLabel* who = nullptr;
        for (QLabel* l : w->findChildren<QLabel*>())
            if (l->text().contains("<img"))
                who = l;
        QVERIFY(who);
        QCOMPARE(who->textFormat(), Qt::PlainText);
        delete w;
        m.shutdown();
    }

    void toolTipsOfMessagesArePlainText()
    {
        // a tool tip that looks like HTML is shown as such: anybody could make TeamSpeak load a picture from their share
        Data data;
        ChatLoggerModule m;
        m.init();
        const QString evil = QStringLiteral("<img src=\"//example.invalid/share/x.png\">");
        m.onChatMessage(serverMessage(evil));
        ChatLogWindow::open();
        QWidget* w = chatLogWindow();
        QVERIFY(w);
        QTreeWidgetItem* row = w->findChild<QTreeWidget*>("entries")->topLevelItem(0);
        QVERIFY(row);
        QCOMPARE(row->text(6), evil);
        QVERIFY2(!row->toolTip(6).contains("<img"), qPrintable(row->toolTip(6)));
        QVERIFY(row->toolTip(6).contains("example.invalid"));
        delete w;
        m.shutdown();
    }
};
DOA_TEST(DbModuleTests)
#include "test_db_modules.moc"
