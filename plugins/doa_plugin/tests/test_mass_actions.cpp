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

#include "fake_server.h"

#include "core/general_settings.h"
#include "core/hub.h"
#include "logic/bans/ban_logic.h"
#include "modules/backup/channel_backup.h"
#include "modules/mass_actions/common.h"
#include "modules/mass_actions/mass_actions_module.h"
#include "modules/mass_actions/messaging.h"
#include "modules/mass_actions/moves.h"
#include "modules/mass_actions/punish.h"
#include "ui/ban_manager_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

using namespace doa;

namespace {
void runItem(const QList<MenuItemSpec>& items, const QString& text, uint64 sch, uint64 selected = 0)
{
    for (const MenuItemSpec& i : items)
        if (i.text == text) {
            i.handler(sch, selected);
            return;
        }
    QFAIL(qPrintable(text));
}

void click(QWidget* w, const char* button)
{
    QVERIFY(w);
    auto* b = w->findChild<QPushButton*>(QLatin1String(button));
    QVERIFY(b);
    b->click();
}

// Ban All Clients from Server: everyone in the picker, "Yes" in the confirmation.
void startBanAll(uint64 sch, const QString& reason = QString(), int amount = 0, const QString& unit = QString())
{
    runItem(mass::punishTopItems(), QString::fromUtf8("Ban All Clients from Server…"), sch);
    QTRY_VERIFY(FakeServer::window("doa_picker"));
    QWidget* picker = FakeServer::window("doa_picker");
    QTRY_VERIFY(picker->findChild<QPushButton*>("run")->isEnabled());
    picker->findChild<QLineEdit*>("reason")->setText(reason);
    picker->findChild<QCheckBox*>("banPermanent")->setChecked(!amount);
    if (amount) {
        picker->findChild<QSpinBox*>("banAmount")->setValue(amount);
        picker->findChild<QComboBox*>("banUnit")->setCurrentText(unit);
        QCOMPARE(picker->findChild<QComboBox*>("banUnit")->currentText(), unit);
    }
    FakeServer::onDialog("doa_confirm", [](QWidget* w) { click(w, "yes"); });
    click(picker, "run");
}

BanEntry myBan(const FakeServer& s, uint64 sch, uint64 id)
{
    BanEntry b;
    b.id = id;
    b.invokerDbId = s.myDb(sch);
    return b;
}

void answerWhenSent(FakeServer& s, const QString& what, unsigned error = ERROR_ok, const QString& message = "ok")
{
    QTRY_VERIFY2(s.unanswered(what) > 0, qPrintable(what));
    s.answer(what, error, message);
}

// A whole Ban All run that creates the bans `ids`.
void finishedBanAll(FakeServer& s, uint64 sch, const QList<uint64>& ids)
{
    startBanAll(sch);
    answerWhenSent(s, "banList", ERROR_database_empty_result);  // before: no bans
    answerWhenSent(s, "ban");
    QTRY_COMPARE(s.unanswered("banList"), 1);  // after
    for (uint64 id : ids)
        Plugin::instance().state().onBan(sch, myBan(s, sch, id));
    QCOMPARE(s.answer("banList"), 1);
    QVERIFY(!mass::massActionBusy());
}

// Flood Protection on: the steps of an action are sent one after another, `ms` apart.
void pace(int ms)
{
    GeneralSettings g;
    g.floodProtection = true;
    g.floodIntervalMs = ms;
    g.save(Plugin::instance().settings());
}

// Opens a channel menu item's picker and runs it with everyone ticked.
void runPicker(const QList<MenuItemSpec>& items, const QString& text, uint64 sch, uint64 channel)
{
    runItem(items, text, sch, channel);
    QTRY_VERIFY(FakeServer::window("doa_picker"));
    QWidget* picker = FakeServer::window("doa_picker");
    QTRY_VERIFY(picker->findChild<QPushButton*>("run")->isEnabled());
    click(picker, "run");
}

// The tab is connected to another server now.
void otherServer(FakeServer& s, uint64 tab)
{
    s.tabs[tab].serverUid = QStringLiteral("S2");
    Plugin::instance().state().onConnectStatus(tab, STATUS_CONNECTING);  // (drops the cached server)
}

// "Undo Last Mass Ban", confirming it when it asks.
void undoBan(uint64 sch)
{
    FakeServer::onDialog("doa_question", [](QWidget* w) { click(w, "yes"); });
    runItem(mass::punishTopItems(), "Undo Last Mass Ban", sch);
    QTest::qWait(50);
    FakeServer::forgetDialogs();
}
}  // namespace

class MassActionTests : public QObject {
    Q_OBJECT
  private slots:
    // ---- Undo Last Mass Ban
    void undoRemovesTheLastRunsBans()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        s.addClient(3, "B", 10);
        finishedBanAll(s, tab, {11, 12});
        undoBan(tab);
        QCOMPARE(s.targets("banDelete"), (QList<uint64>{11, 12}));
    }

    void banLastsAsLongAsTheWindowSays_data()
    {
        QTest::addColumn<int>("amount");
        QTest::addColumn<QString>("unit");
        QTest::addColumn<QString>("seconds");
        QTest::newRow("permanent") << 0 << QString() << "0";
        QTest::newRow("minutes") << 5 << "Minutes" << "300";
        QTest::newRow("hours") << 2 << "Hours" << "7200";
        QTest::newRow("days") << 3 << "Days" << "259200";
    }
    void banLastsAsLongAsTheWindowSays()
    {
        QFETCH(int, amount);
        QFETCH(QString, unit);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        startBanAll(tab, "bye", amount, unit);
        answerWhenSent(s, "banList", ERROR_database_empty_result);
        QTRY_COMPARE(s.count("ban"), 1);
        QTEST(s.of("ban").first().more, "seconds");
    }

    void undoLeavesOtherBansOfMine()
    {
        // somebody banned by hand while the run was going on: another reason or another time
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        startBanAll(tab, "raid");
        answerWhenSent(s, "banList", ERROR_database_empty_result);
        answerWhenSent(s, "ban");
        QTRY_COMPARE(s.unanswered("banList"), 1);
        BanEntry ofRun = myBan(s, tab, 11), otherReason = myBan(s, tab, 12), otherTime = myBan(s, tab, 13);
        ofRun.reason = otherTime.reason = "raid";
        otherReason.reason = "spam";
        otherTime.duration = 60;
        for (const BanEntry& b : {ofRun, otherReason, otherTime})
            Plugin::instance().state().onBan(tab, b);
        s.answer("banList");
        undoBan(tab);
        QCOMPARE(s.targets("banDelete"), QList<uint64>{11});
    }

    void movesIntoMyChannelStopWhenIChangedIt_data()
    {
        QTest::addColumn<QString>("item");
        QTest::addColumn<bool>("top");
        QTest::newRow("everyone") << QString::fromUtf8("Move All Clients to My Channel…") << true;
        QTest::newRow("one channel") << QString::fromUtf8("Move Clients to My Channel…") << false;
        QTest::newRow("from my channel") << QString::fromUtf8("Move My Channel's Clients Here…") << false;
    }
    void movesIntoMyChannelStopWhenIChangedIt()
    {
        QFETCH(QString, item);
        QFETCH(bool, top);
        const bool away = item.contains("Here");
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        s.addChannel(30, "Other");
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", away ? 10 : 20);
        runItem(top ? mass::moveTopItems() : mass::moveChannelItems(), item, tab, 20);
        QTRY_VERIFY(FakeServer::window("doa_picker"));
        QWidget* picker = FakeServer::window("doa_picker");
        QTRY_VERIFY(picker->findChild<QPushButton*>("run")->isEnabled());
        s.clients[1].channel = 30;  // I went somewhere else while the window was open
        click(picker, "run");
        QTest::qWait(30);
        QVERIFY(s.of("move").isEmpty());
        QVERIFY2(s.lastLine().contains("nobody was moved"), qPrintable(s.lastLine()));
    }

    void offlineMessageReachesWhoLeftMeanwhile()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        s.addClient(3, "B", 10);
        pace(100);
        runItem(mass::messagingTopItems(), QString::fromUtf8("Offline Message All Clients…"), tab);
        QTRY_VERIFY(FakeServer::window("doa_picker"));
        QWidget* picker = FakeServer::window("doa_picker");
        auto* text = picker->findChild<QPlainTextEdit*>("message");
        auto* run = picker->findChild<QPushButton*>("run");
        QCOMPARE(picker->findChild<QLineEdit*>("subject")->maxLength(), 200);
        text->setPlainText(QString(4097, 'x'));  // longer than the server takes: not for everybody to fail afterwards
        QTest::qWait(30);
        QVERIFY(!run->isEnabled());
        text->setPlainText("hello");
        picker->findChild<QLineEdit*>("subject")->setText("about you");
        QTRY_VERIFY(run->isEnabled());
        click(picker, "run");
        QTRY_COMPARE(s.count("offlineMessage"), 1);
        s.clients.remove(3);  // both are offline before the second one's turn
        s.clients.remove(2);
        s.answer("offlineMessage");
        QTRY_COMPARE(s.count("offlineMessage"), 2);
        QStringList to;
        for (const FakeServer::Sent& m : s.of("offlineMessage")) {
            to << m.text;
            QCOMPARE(m.more, QString("about you"));
        }
        to.sort();
        QCOMPARE(to, (QStringList{"uid-2: hello", "uid-3: hello"}));
        s.answer("offlineMessage");
        QTRY_VERIFY(!mass::massActionBusy());
    }

    void undoSaysWhatItWillRemove()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        finishedBanAll(s, tab, {21, 22, 23});
        QString asked;
        FakeServer::onDialog("doa_question", [&](QWidget* w) {
            asked = w->findChild<QLabel*>("text")->text();
            click(w, "no");
        });
        runItem(mass::punishTopItems(), "Undo Last Mass Ban", tab);
        QVERIFY2(asked.contains("3 ban entries"), qPrintable(asked));
        QVERIFY2(asked.contains("Ban All Clients from Server"), qPrintable(asked));
        QTest::qWait(30);
        QVERIFY(s.of("banDelete").isEmpty());  // No keeps the bans
        undoBan(tab);                          // and the record
        QCOMPARE(s.count("banDelete"), 3);
    }

    void undoNeverRemovesAnEarlierRunsBans_data()
    {
        QTest::addColumn<bool>("beforeFails");
        QTest::newRow("the list before the bans could not be read") << true;
        QTest::newRow("the list after the bans could not be read") << false;
    }
    void undoNeverRemovesAnEarlierRunsBans()
    {
        QFETCH(bool, beforeFails);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        finishedBanAll(s, tab, {11, 12});
        s.sent.clear();
        // a second run whose bans are not known: "not available for this run" must not mean "of the run before"
        startBanAll(tab);
        answerWhenSent(s, "banList", beforeFails ? ERROR_permissions_client_insufficient : ERROR_database_empty_result, "no");
        answerWhenSent(s, "ban");
        if (!beforeFails)
            answerWhenSent(s, "banList", ERROR_permissions_client_insufficient, "no");
        QTRY_VERIFY(!mass::massActionBusy());
        undoBan(tab);
        QVERIFY(s.of("banDelete").isEmpty());
        QVERIFY2(s.lastLine().startsWith("Nothing to undo"), qPrintable(s.lastLine()));
    }

    // ---- the ban list is being read: the mass ban already counts as running
    void nothingElseStartsWhileTheBanListIsRead()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        startBanAll(tab);
        QTRY_COMPARE(s.count("banList"), 1);
        QVERIFY(mass::massActionBusy());
        QVERIFY(!mass::runSteps(tab, "Other", {{"x", [](const QByteArray&) { return unsigned(ERROR_ok); }}}, 0));
        QCOMPARE(s.answer("banList", ERROR_database_empty_result), 1);
        QTRY_COMPARE(s.count("ban"), 1);  // the ban itself is not refused by its own reservation
        QCOMPARE(s.targets("ban"), QList<uint64>{2});
    }

    void cancelWhileTheBanListIsReadBansNobody()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        startBanAll(tab);
        QTRY_COMPARE(s.count("banList"), 1);
        emit Hub::instance().cancelRequested();
        QVERIFY2(s.printedContains("cancelled"), qPrintable(s.lastLine()));
        QVERIFY(!mass::massActionBusy());
        QCOMPARE(s.answer("banList", ERROR_database_empty_result), 1);
        QTest::qWait(50);
        QVERIFY(s.of("ban").isEmpty());
    }

    void disconnectWhileTheBanListIsReadFreesTheQueue()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        startBanAll(tab);
        QTRY_COMPARE(s.count("banList"), 1);
        s.disconnectTab(tab);
        QVERIFY(!mass::massActionBusy());
        QVERIFY(s.of("ban").isEmpty());
    }

    // ---- a paced action: someone left the channel before their turn
    void kickFromAChannelNeverFollowsSomeoneIntoAnother_data()
    {
        QTest::addColumn<QString>("item");
        QTest::newRow("kick") << QString::fromUtf8("Kick Clients from Channel…");
        QTest::newRow("channel ban") << QString::fromUtf8("Channel Ban Clients…");
    }
    void kickFromAChannelNeverFollowsSomeoneIntoAnother()
    {
        QFETCH(QString, item);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        s.addChannel(30, "Other");
        const uint64 tab = s.addTab(1, 10);
        Plugin::instance().state().onChannelGroup(tab, 7, "Channel Ban", 1);
        s.addClient(2, "A", 20);
        s.addClient(3, "B", 20);
        pace(100);
        ActionSummary summary;
        QObject context;
        connect(&Plugin::instance().queue(), &ActionQueue::finished, &context, [&](const ActionSummary& r) { summary = r; });
        runPicker(mass::punishChannelItems(), item, tab, 20);
        s.clients[3].channel = 30;  // B goes elsewhere on their own before their turn
        QElapsedTimer t;
        for (t.start(); mass::massActionBusy() && t.elapsed() < 5000;) {
            s.answer("kickChannel");
            s.answer("channelGroup");
            QTest::qWait(20);
        }
        QCOMPARE(s.targets("kickChannel"), QList<uint64>{2});
        QCOMPARE(summary.skipped, 1);
        QVERIFY(summary.skippedTargets.first().startsWith("B"));
        if (item.startsWith("Channel Ban"))
        {
            QCOMPARE(s.targets("channelGroup"), (QList<uint64>{1002, 1003}));  // the group belongs to the channel, also without them
            for (const FakeServer::Sent& g : s.of("channelGroup"))
                QCOMPARE(g.more, QString("7@20"));  // "Channel Ban" in the clicked channel, not where they went
        }
    }

    void channelBanSaysWhenNobodyIsKicked()
    {
        // nobody can be kicked from the default channel: the window must not promise it
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        Plugin::instance().state().onChannelGroup(tab, 7, "Channel Ban", 1);
        s.addClient(2, "A", 10);
        s.addClient(3, "B", 20);
        const auto says = [&](uint64 channel) {
            runItem(mass::punishChannelItems(), QString::fromUtf8("Channel Ban Clients…"), tab, channel);
            const std::unique_ptr<QWidget> picker(FakeServer::window("doa_picker"));
            QString all;
            for (const QLabel* l : picker->findChildren<QLabel*>())
                all += l->text();
            return all;
        };
        QVERIFY2(says(20).contains("kick them from it"), qPrintable(says(20)));
        QVERIFY2(!says(10).contains("kick them from it") && says(10).contains("They stay in it"), qPrintable(says(10)));
    }

    void kickAllFromTheirChannelsLeavesTheDefaultChannelAlone()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 20);
        s.addClient(3, "B", 20);
        pace(100);
        runPicker(mass::punishTopItems(), QString::fromUtf8("Kick All Clients from Their Channels…"), tab, 0);
        s.clients[3].channel = 10;
        QElapsedTimer t;
        for (t.start(); mass::massActionBusy() && t.elapsed() < 5000;) {
            s.answer("kickChannel");
            QTest::qWait(20);
        }
        QCOMPARE(s.targets("kickChannel"), QList<uint64>{2});
    }

    // ---- the tab is on another server by the time the user goes on
    void moveStopsWhenTheServerChangedDuringThePassword()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room", false, true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        bool asked = false;
        FakeServer::onDialog("doa_password", [&](QWidget* d) {
            asked = true;
            otherServer(s, tab);
            click(d, "ok");
        });
        runItem(mass::moveChannelItems(), QString::fromUtf8("Move All Clients from Server Here…"), tab, 20);
        QVERIFY(asked);
        QVERIFY(!FakeServer::window("doa_picker"));  // channel 20 is something else there
    }

    void messengerWindowIsForItsServerOnly()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        runItem(mass::messagingTopItems(), QString::fromUtf8("Message All Channels…"), tab);
        QWidget* w = FakeServer::window("doa_channels_message");
        QVERIFY(w);
        w->findChild<QPlainTextEdit*>("message")->setPlainText("hello");
        otherServer(s, tab);
        click(w, "run");
        QVERIFY(!mass::massActionBusy());
        QVERIFY(s.of("moveMe").isEmpty() && s.of("channelMessage").isEmpty());
        QVERIFY2(s.lastLine().contains("another server"), qPrintable(s.lastLine()));
    }

    // ---- Channel Backup was disabled by CrashGuard: nothing is recorded any more
    void undoDeleteAllSaysWhenThereIsNoBackup()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        runItem(mass::punishTopItems(), "Undo Delete All Channels", tab);
        QVERIFY2(s.lastLine().contains("not available"), qPrintable(s.lastLine()));
    }

    // ---- Ban List Manager > Import…
    void importAddsTheBansThatAreNotThereYet()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        const qint64 now = QDateTime::currentSecsSinceEpoch();
        BanEntry here, timed, over, unending;
        here.name = "here";
        timed.name = "timed";
        timed.created = static_cast<uint64>(now - 3600);
        timed.duration = 7200;
        timed.reason = "an hour is left";
        over.name = "over";
        over.created = 1000;
        over.duration = 1;
        unending.uid = "uid=";
        QJsonArray list = exportBans({here, timed, unending}, now);
        list.append(exportBans({over}, 500).first());
        QTemporaryDir dir;
        const QString path = dir.filePath("bans.json");
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(list).toJson());
        f.close();
        BanManagerWindow::open(tab);
        const std::unique_ptr<QWidget> w(FakeServer::window("doa_ban_manager"));
        QVERIFY(w);
        here.id = 5;
        Plugin::instance().state().onBan(tab, here);
        s.answer("banList");
        QTimer::singleShot(100, [path] {
            for (QWidget* t : QApplication::topLevelWidgets())
                if (auto* d = qobject_cast<QFileDialog*>(t); d && d->isVisible()) {
                    d->findChild<QLineEdit*>("fileNameEdit")->setText(path);
                    QMetaObject::invokeMethod(d, d->selectedFiles().value(0) == path ? "accept" : "reject");
                }
        });
        QString question;
        FakeServer::onDialog("doa_question", [&](QWidget* d) {
            for (const QLabel* l : d->findChildren<QLabel*>())
                question += l->text();
            click(d, "yes");
        });
        click(w.get(), "importBans");
        QElapsedTimer t;
        for (t.start(); mass::massActionBusy() && t.elapsed() < 5000;) {
            s.answer("banAdd");
            QTest::qWait(20);
        }
        QVERIFY2(question.contains("Add 2 ban(s)") && question.contains("1 already"), qPrintable(question));
        QCOMPARE(s.count("banAdd"), 2);
        QCOMPARE(s.of("banAdd").at(0).text, QString("|timed||: an hour is left"));
        const int left = s.of("banAdd").at(0).more.toInt();
        QVERIFY2(left > 3500 && left <= 3600, qPrintable(QString::number(left)));
        QCOMPARE(s.of("banAdd").at(1).text, QString("||uid=|: "));
        QCOMPARE(s.of("banAdd").at(1).more, QString("0"));
    }

    // ---- Delete All Channels
    void deleteAllAsksOnlyWhenItCanRun()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        QVERIFY(mass::runSteps(tab, "Other", {{"x", [](const QByteArray&) { return unsigned(ERROR_ok); }}}, 0));  // waits for an answer
        bool asked = false;
        FakeServer::onDialog("doa_confirm_typed", [&](QWidget* w) {
            asked = true;
            click(w, "cancel");
        });
        runItem(mass::punishTopItems(), QString::fromUtf8("Delete All Channels…"), tab);
        QVERIFY(!asked);
        QVERIFY2(s.lastLine().contains("still running"), qPrintable(s.lastLine()));
    }

    void deleteAllDeletesAlsoWithPeopleInside()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        s.addChannel(30, "Below", false, false, 20);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 20);
        FakeServer::onDialog("doa_question", [](QWidget* w) { click(w, "yes"); });  // (no channel backup runs here)
        FakeServer::onDialog("doa_confirm_typed", [](QWidget* w) {
            w->findChild<QLineEdit*>("word")->setText("DELETE");
            click(w, "ok");
        });
        runItem(mass::punishTopItems(), QString::fromUtf8("Delete All Channels…"), tab);
        QElapsedTimer t;
        for (t.start(); mass::massActionBusy() && t.elapsed() < 5000;) {
            s.answer("deleteChannel");
            QTest::qWait(20);
        }
        QVERIFY(s.targets("deleteChannel").contains(20));
        QVERIFY(!s.targets("deleteChannel").contains(10));  // the default channel cannot be deleted
        for (const FakeServer::Sent& d : s.of("deleteChannel"))
            QCOMPARE(d.more, QString("force"));
    }

    void aDeleteAllRunEndsAlsoAfterAnError()
    {
        // an error disables Mass Actions during the run: what I delete by hand later is not part of it
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        s.addChannel(30, "Room 2");
        const uint64 tab = s.addTab(1, 10);
        ChannelBackupModule backup;
        backup.setBatchWindowMs(20);
        backup.init();
        backup.backupNow(tab, 20);
        const auto copied = [&] {
            for (const auto& r : s.of("permList"))
                backup.onChannelPermListFinished(tab, r.target);
            return backup.pendingBackups(tab) == 0;
        };
        QTRY_VERIFY(copied());
        MassActionsModule module;
        mass::setMassModule(&module);
        FakeServer::onDialog("doa_confirm_typed", [](QWidget* w) {
            w->findChild<QLineEdit*>("word")->setText("DELETE");
            click(w, "ok");
        });
        runItem(mass::punishTopItems(), QString::fromUtf8("Delete All Channels…"), tab);
        QTRY_COMPARE(s.count("deleteChannel"), 2);
        module.setDisabledByGuard("test");
        backup.onChannelDeleted(tab, 20, 1, "Me");
        s.answer("deleteChannel");
        QTRY_VERIFY(!mass::massActionBusy());
        QTest::qWait(60);
        backup.onChannelDeleted(tab, 30, 1, "Me");
        mass::setMassModule(nullptr);
        QCOMPARE(backup.deleted("S1").size(), 2);
        for (const ChannelSnapshot& c : backup.deleted("S1"))
            QCOMPARE(c.batch.isEmpty(), c.id == 30);
        backup.shutdown();
    }

    void refusedDeleteAllMarksNoChannels()
    {
        // the run did not start: a channel I delete by hand in the next moments is not part of "Delete All Channels"
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);  // starts the backup of this server
        const auto copied = [&] {
            for (const auto& r : s.of("permList"))
                backup.onChannelPermListFinished(tab, r.target);
            return backup.pendingBackups(tab) == 0;
        };
        QTRY_VERIFY(copied());
        backup.beforeDeleteAll(tab, {20}, [](auto) { return false; });
        backup.onChannelDeleted(tab, 20, 1, "Me");
        QCOMPARE(backup.deleted("S1").size(), 1);
        QVERIFY(backup.deleted("S1").first().batch.isEmpty());
        // a run that started marks them
        s.addChannel(30, "Room 2");
        backup.onChannelCreated(tab, 30, 0, 1);
        QTRY_VERIFY(copied());
        s.addChannel(31, "Below", false, false, 30);
        backup.onChannelCreated(tab, 31, 30, 1);
        QTRY_VERIFY(copied());
        backup.beforeDeleteAll(tab, {30}, [](auto) { return true; });
        backup.onChannelDeleted(tab, 31, 1, "Me");  // (announced before its parent)
        backup.onChannelDeleted(tab, 30, 1, "Me");
        QCOMPARE(backup.deleted("S1").size(), 3);
        for (const ChannelSnapshot& c : backup.deleted("S1"))
            QCOMPARE(c.batch.isEmpty(), c.id == 20);
        // right after the run I create a channel and delete it again by hand: "Undo" must not bring that one back
        s.addChannel(40, "Mistake");
        backup.onChannelCreated(tab, 40, 0, 1);
        backup.onChannelDeleted(tab, 40, 1, "Me");
        QCOMPARE(backup.deleted("S1").last().name, QString("Mistake"));
        QVERIFY(backup.deleted("S1").last().batch.isEmpty());
        backup.shutdown();
    }
    void channelBanReportsAReusedClientId()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "Old", 20);
        s.addClient(3, "Other", 20);
        Plugin::instance().state().onChannelGroup(tab, 7, "Channel Ban", 1);
        runItem(mass::punishChannelItems(), QString::fromUtf8("Channel Ban Clients…"), tab, 20);
        QWidget* picker = FakeServer::window("doa_picker");
        QVERIFY(picker);
        // the client ID goes to someone else between reading the list and the action
        s.onChannelRead = [&] {
            s.clients[2].uid = "uid-new";
            s.clients[2].nick = "Newcomer";
        };
        ActionSummary summary;
        QObject context;
        connect(&Plugin::instance().queue(), &ActionQueue::finished, &context, [&](const ActionSummary& r) { summary = r; });
        click(picker, "run");
        s.onChannelRead = nullptr;
        s.answer("channelGroup");
        s.answer("kickChannel");
        QTRY_VERIFY(!mass::massActionBusy());
        QCOMPARE(s.targets("channelGroup"), QList<uint64>{1003});  // only the other one
        QCOMPARE(s.targets("kickChannel"), QList<uint64>{3});
        QCOMPARE(summary.ok, 2);
        QCOMPARE(summary.skippedTargets, QStringList{"Old"});  // by the name it had, not the newcomer's
    }
    void chatTabsOfNamesWithAmpersandAreClosed()
    {
        QTabWidget tabs;
        tabs.setTabsClosable(true);
        QStringList closed;
        const auto add = [&](const QString& text) {
            auto* page = new QWidget;
            tabs.addTab(page, text);
            auto* b = new QPushButton(&tabs);
            connect(b, &QPushButton::clicked, &tabs, [&closed, text] { closed << text; });
            tabs.tabBar()->setTabButton(tabs.count() - 1, QTabBar::RightSide, b);
        };
        add("Tom&Jerry");  // was there before
        add("Tom&Jerry");
        add("Bonnie&&Clyde");  // escaped, as Qt wants it
        add("Someone else");
        QCOMPARE(mass::closeNewChatTabs(&tabs, 1, {"Tom&Jerry", "Bonnie&Clyde"}), 2);
        QCOMPARE(closed, (QStringList{"Bonnie&&Clyde", "Tom&Jerry"}));
    }

    // ---- recreating channels and mass actions exclude each other
    void undoDeleteAllWaitsForTheRunningAction()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        ChannelBackupModule backup;
        backup.init();
        QVERIFY(mass::runSteps(tab, "Other", {{"x", [](const QByteArray&) { return unsigned(ERROR_ok); }}}, 0));  // waits for an answer
        backup.undoDeleteAll(tab);
        QVERIFY2(s.lastLine().contains("still running"), qPrintable(s.lastLine()));
        QVERIFY(!backup.recreate(tab, {"1@1"}, true));
        backup.shutdown();
    }

    void cancelDuringThePasswordQuestionRecreatesNothing()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room", false, true);
        const uint64 tab = s.addTab(1, 10);
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);
        const auto copied = [&] {
            for (const auto& r : s.of("permList"))
                backup.onChannelPermListFinished(tab, r.target);
            return backup.pendingBackups(tab) == 0;
        };
        QTRY_VERIFY(copied());
        backup.onChannelDeleted(tab, 20, 7, "Admin");
        s.channels.remove(20);
        bool asked = false;
        FakeServer::onDialog("doa_password", [&](QWidget* d) {
            asked = true;
            emit Hub::instance().cancelRequested();  // (its hotkey works while a window is open)
            click(d, "ok");
        });
        QVERIFY(backup.recreate(tab, {ChannelBackupModule::key(backup.deleted("S1").last())}, true));
        QTRY_VERIFY(asked);
        QTRY_VERIFY(!mass::massActionBusy());
        QTest::qWait(50);
        QCOMPARE(s.count("createChannel"), 0);
        QVERIFY(!backup.recreating());
        QVERIFY2(s.lastLine().contains("Cancelled."), qPrintable(s.lastLine()));
        backup.shutdown();
    }

    void recreatedChannelGetsItsPeopleBack_data()
    {
        QTest::addColumn<bool>("cancelled");
        QTest::newRow("to the end") << false;
        QTest::newRow("cancelled") << true;
    }
    void recreatedChannelGetsItsPeopleBack()
    {
        QFETCH(bool, cancelled);
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room");
        s.addChannel(30, "Room 2");
        s.addChannel(40, "Room 3");
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 20);
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);
        const auto copied = [&] {
            for (const auto& r : s.of("permList"))
                backup.onChannelPermListFinished(tab, r.target);
            return backup.pendingBackups(tab) == 0;
        };
        QTRY_VERIFY(copied());
        QStringList keys;
        for (uint64 id : {20, 30, 40}) {
            backup.onChannelDeleted(tab, id, 7, "Admin");
            s.channels.remove(id);
            keys << ChannelBackupModule::key(backup.deleted("S1").last());
        }
        s.clients[5].channel = 10;
        QVERIFY(backup.recreate(tab, keys, true));
        QTRY_COMPARE(s.count("createChannel"), 1);
        QVERIFY(mass::massActionBusy());  // no mass action starts in between: the people could not be moved back then
        const auto created = [&](uint64 id) {
            const QString name = s.of("createChannel").last().text;
            s.addChannel(id, name);
            backup.onChannelCreated(tab, id, 0, 1);
        };
        created(50);
        QTRY_COMPARE(s.count("createChannel"), 2);
        if (cancelled) {
            emit Hub::instance().cancelRequested();
            created(60);  // it was on its way: the server creates it anyway
            QTRY_VERIFY(!backup.recreating());
            QVERIFY2(s.lastLine().contains("Recreated 2 channels.") && s.lastLine().contains("Room 3 (stopped)"), qPrintable(s.lastLine()));
            QCOMPARE(s.count("createChannel"), 2);
            QCOMPARE(backup.deleted("S1").size(), 1);
            QVERIFY(!mass::massActionBusy());
            QCOMPARE(s.count("move"), 0);
        } else {
            created(60);
            QTRY_COMPARE(s.count("createChannel"), 3);
            created(70);
            QTRY_COMPARE(s.count("move"), 1);
            QCOMPARE(s.of("move").first().target, uint64(5));
            QCOMPARE(s.answer("move"), 1);
            QTRY_VERIFY(!mass::massActionBusy());
        }
        backup.shutdown();
    }

    // ---- Message All Channels from my own temporary channel: it is gone when I leave it
    void messengerAsksBeforeATemporaryChannelIsLost()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Mine");
        s.channels[20].permanent = false;
        const uint64 tab = s.addTab(1, 20);
        const auto send = [&](const char* answer) {
            bool asked = false;
            FakeServer::onDialog("doa_question", [&](QWidget* d) {
                asked = true;
                click(d, answer);
            });
            click(FakeServer::window("doa_channels_message"), "run");
            FakeServer::forgetDialogs();
            return asked;
        };
        const auto open = [&] {
            runItem(mass::messagingTopItems(), QString::fromUtf8("Message All Channels…"), tab);
            FakeServer::window("doa_channels_message")->findChild<QPlainTextEdit*>("message")->setPlainText("hello");
        };
        open();
        QVERIFY(send("no"));
        QVERIFY(!mass::massActionBusy());
        QCOMPARE(s.count("moveMe"), 0);
        QVERIFY(send("yes"));  // the window and its text are still there
        QTRY_VERIFY_WITH_TIMEOUT(driveMessenger(s, tab), 8000);
        QCOMPARE(s.count("channelMessage"), 2);
        QTRY_VERIFY(!FakeServer::window("doa_channels_message"));
        s.addClient(5, "Guest", 20);  // somebody stays in it: nothing is lost
        open();
        QVERIFY(!send("no"));
        QTRY_VERIFY_WITH_TIMEOUT(driveMessenger(s, tab), 8000);
    }

    // ---- Message All Channels from a channel with a password
    void messengerReturnsToTheChannelThePasswordIsFor()
    {
        FakeServer s;
        const uint64 tab = messengerServer(s);
        // someone moves me while I type the password of my channel
        startMessenger(tab, "secret", [&] { s.clients[1].channel = 30; });
        QTRY_VERIFY_WITH_TIMEOUT(driveMessenger(s, tab), 8000);
        const FakeServer::Sent last = s.of("moveMe").last();
        QCOMPARE(last.target, uint64(20));  // the channel I was asked about
        QCOMPARE(last.text, QString("secret"));
        for (const auto& m : s.of("moveMe"))
            QVERIFY(m.target == 20 || m.text.isEmpty());  // its password goes nowhere else
        QCOMPARE(s.clients[1].channel, uint64(20));
    }

    void messengerTriesTheWayHomeOnce()
    {
        FakeServer s;
        const uint64 tab = messengerServer(s);
        refuseHome_ = true;
        startMessenger(tab, "wrong", {});
        QTRY_VERIFY_WITH_TIMEOUT(driveMessenger(s, tab), 8000);
        refuseHome_ = false;
        QCOMPARE(s.targets("moveMe").count(20), 1);  // refused once, reported once
        QVERIFY2(s.lastLine().contains("Home (invalid channel password)"), qPrintable(s.lastLine()));
    }

  private:
    // Lobby 10, my channel Home 20 (password), Room 30
    static uint64 messengerServer(FakeServer& s)
    {
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Home", false, true);
        s.addChannel(30, "Room");
        return s.addTab(1, 20);
    }

    static void startMessenger(uint64 tab, const QString& password, const std::function<void()>& meanwhile)
    {
        runItem(mass::messagingTopItems(), QString::fromUtf8("Message All Channels…"), tab);
        QWidget* w = FakeServer::window("doa_channels_message");
        QVERIFY(w);
        w->findChild<QPlainTextEdit*>("message")->setPlainText("hello");
        FakeServer::onDialog("doa_password", [password, meanwhile](QWidget* d) {
            if (meanwhile)
                meanwhile();
            d->findChild<QLineEdit*>("password")->setText(password);
            click(d, "ok");
        });
        click(w, "run");
        QVERIFY(mass::massActionBusy());
    }

    // Plays the server: my moves and messages succeed (the way home only unless refuseHome_). True when the run ended.
    bool driveMessenger(FakeServer& s, uint64 tab)
    {
        for (int i = 0; i < s.sent.size(); ++i) {
            if (s.sent.at(i).answered)
                continue;
            s.sent[i].answered = true;
            const FakeServer::Sent r = s.sent.at(i);
            if (r.what == "moveMe" && r.target == 20 && refuseHome_) {
                Plugin::instance().onServerError(FakeServer::answerOf(r, ERROR_channel_invalid_password, "invalid channel password"));
            } else if (r.what == "moveMe") {
                Plugin::instance().onServerError(FakeServer::answerOf(r));
                Plugin::instance().onClientMove(s.enter(tab, 1, s.clients[1].channel, r.target));
            } else if (r.what == "channelMessage") {
                Plugin::instance().onServerError(FakeServer::answerOf(r));
            }
        }
        return !mass::massActionBusy();
    }
    bool refuseHome_ = false;
};
DOA_TEST(MassActionTests)

#include "test_mass_actions.moc"
