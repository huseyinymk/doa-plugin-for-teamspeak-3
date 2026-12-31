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
#include "log_file.h"

#include "core/hub.h"
#include "core/trusted_list.h"
#include "core/general_settings.h"
#include "modules/away/away_module.h"
#include "core/action_queue.h"
#include "core/logger.h"
#include "logic/i18n.h"
#include "modules/backup/channel_backup.h"
#include "modules/channels/join_when_free.h"
#include "modules/channels/kick_old_self.h"
#include "modules/group_toggle/group_toggle_module.h"
#include "modules/mass_actions/moves.h"
#include "modules/protection/anti_channel_join.h"
#include "modules/protection/anti_move.h"
#include "modules/protection/context.h"
#include "modules/protection/follow.h"
#include "modules/protection/last_channel.h"
#include "modules/protection/notifier.h"
#include "modules/protection/spam_blocker.h"
#include "modules/protection/stay_away.h"
#include "modules/tools/connection_history.h"
#include "ui/anti_channel_join_page.h"
#include "ui/anti_move_page.h"
#include "ui/away_page.h"
#include "ui/ban_manager_window.h"
#include "ui/connection_history_window.h"
#include "ui/dialogs.h"
#include "ui/friends_page.h"
#include "plugin_info.h"
#include "ui/general_page.h"
#include "ui/notifier_page.h"
#include "ui/settings_window.h"
#include "ui/spam_blocker_page.h"
#include "ui/themes_page.h"
#include "ui/trusted_page.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QListWidget>
#include <QPushButton>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTextDocumentFragment>
#include <QTreeWidget>
#include <QtTest>

using namespace doa;

namespace {
// The settings pages that hold channel ids, and General.
void registerChannelPages()
{
    SettingsWindow::registerPage({QStringLiteral("general"), QStringLiteral("General"), [] { return new GeneralPage; }});
    SettingsWindow::registerPage({QStringLiteral("antimove"), QStringLiteral("Anti Move"), [] { return new AntiMovePage; }});
    SettingsWindow::registerPage({QStringLiteral("antichanneljoin"), QStringLiteral("Anti Channel Join"), [] { return new AntiChannelJoinPage; }});
    SettingsWindow::registerPage({QStringLiteral("notifier"), QStringLiteral("Channel Notifier"), [] { return new NotifierPage; }});
    SettingsWindow::registerPage({QStringLiteral("away"), QStringLiteral("Away and Auto Reply"), [] { return new AwayPage; }});
}
// The row of a channel list that stands for `channel` (-1 = none).
int rowOf(const QListWidget* list, uint64 channel)
{
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->data(Qt::UserRole).toULongLong() == channel)
            return i;
    return -1;
}

void click(QWidget* w, const char* button)
{
    QVERIFY(w);
    auto* b = w->findChild<QPushButton*>(QLatin1String(button));
    QVERIFY(b);
    b->click();
}

GuardRule moveBackRule()
{
    GuardRule r;
    r.enabled = true;
    r.action = GuardAction::MoveBack;
    r.message.enabled = false;
    return r;
}

// The channels every test uses: Lobby 10 (default), Room 20, Other 30.
void standardChannels(FakeServer& s)
{
    s.addChannel(10, "Lobby", true);
    s.addChannel(20, "Room");
    s.addChannel(30, "Other");
}

// "Mute locally" of the two guards: Stay Away (my channel, 20) and Anti Channel Join (30, 40).
struct Mutes {
    FakeServer s;
    uint64 tab = 0;
    StayAwayModule stayAway;
    AntiChannelJoinModule rules;
    Mutes()
    {
        standardChannels(s);
        s.addChannel(40, "Other 2");
        tab = s.addTab(1, 20);
        s.addClient(5, "Guest", 10);
        GuardRule r = moveBackRule();
        r.action = GuardAction::MuteLocal;
        StayAwayConfig c = StayAwayModule::config();
        c.enabled = true;
        c.rule = r;
        StayAwayModule::saveConfig(c);
        AntiChannelJoinModule::saveRules("S1", {{30, r}, {40, r}});
        stayAway.init();
        rules.init();
    }
    // Client 5 goes there; the modules see it in this order (as in core/modules.cpp).
    void go(uint64 to)
    {
        const ClientMoveEvent ev = s.enter(tab, 5, s.clients[5].channel, to);
        stayAway.onClientMove(ev);
        rules.onClientMove(ev);
        QTest::qWait(10);
    }
    void setMuted(bool on)  // by hand
    {
        on ? void(s.muted.insert(5)) : void(s.muted.remove(5));
        stayAway.onClientUpdated(tab, 5);
        rules.onClientUpdated(tab, 5);
    }
    bool muted() const { return s.muted.contains(5); }
};
}  // namespace

// The protection modules on a faked server.
class ProtectionModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void cleanup() { setLanguage("en"); }  // also after a test that failed

    // ---- the escalation of one channel does not depend on another channel's rule
    void escalationOfOneChannelSurvivesAnotherRule()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Intruder", 10);
        GuardRule slow = moveBackRule();
        slow.escalate = true;
        slow.escalateCount = 1;
        slow.escalateMinutes = 30;
        GuardRule quick = slow;
        quick.escalateCount = 5;
        quick.escalateMinutes = 1;
        AntiChannelJoinModule::saveRules("S1", {{20, slow}, {30, quick}});
        AntiChannelJoinModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        m.onClientMove(s.enter(tab, 5, 10, 30));
        QCOMPARE(s.count("move"), 2);
        QCOMPARE(s.count("kickServer"), 0);
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("kickServer"), 1);  // more than 1 join within 30 min
    }

    void historyConnectsAsTyped()
    {
        // the default port is not named: with a port, TeamSpeak may skip the server's DNS record
        FakeServer s;
        standardChannels(s);
        s.addTab(1, 10);
        static QStringList addresses;
        addresses.clear();
        TS3Functions f = ts3();
        f.guiConnect = [](PluginConnectTab, const char*, const char* address, const char*, const char*, const char*, const char*, const char*, const char*, const char*,
                          const char*, const char*, const char*, const char*, uint64*) -> unsigned {
            addresses << QString::fromUtf8(address);
            return ERROR_ok;
        };
        Plugin::instance().setFunctions(f);
        for (int port : {9987, 9988}) {
            HistoryEntry entry;
            entry.key = QString::number(port);
            entry.typedHost = "ts.example.com";
            entry.typedPort = static_cast<quint16>(port);
            entry.last = QDateTime::currentDateTime().addSecs(port);
            ConnectionHistoryModule::change([&](HistoryStore& h) { h.recordConnect(entry); });
        }
        ConnectionHistoryWindow::open();
        auto* tree = FakeServer::window("doa_connection_history")->findChild<QTreeWidget*>();
        for (int i = 0; i < 2; ++i)
            emit tree->itemActivated(tree->topLevelItem(i), 0);
        addresses.sort();
        QCOMPARE(addresses, (QStringList{"ts.example.com", "ts.example.com:9988"}));
        // Enter on a row that the search hides (it is still the current one): nothing is connected
        addresses.clear();
        tree->setCurrentItem(tree->topLevelItem(0));
        FakeServer::window("doa_connection_history")->findChild<QLineEdit*>()->setText("no such server");
        QTRY_VERIFY(tree->topLevelItem(0)->isHidden());
        emit tree->itemActivated(tree->topLevelItem(0), 0);
        QVERIFY(addresses.isEmpty());
        for (int port : {9987, 9988})
            ConnectionHistoryModule::remove(QString::number(port));
    }

    void someoneMovedInByOthersIsNotKicked()
    {
        // an AFK bot (or a prankster) drags them in again and again: they did not "keep joining"
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        s.addClient(6, "Prankster", 30);
        GuardRule r = moveBackRule();
        r.escalate = true;
        r.escalateCount = 2;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        for (int i = 0; i < 5; ++i) {
            ClientMoveEvent ev = s.enter(tab, 5, 10, 20);
            ev.kind = ClientMoveEvent::Moved;
            ev.moverId = 6;
            m.onClientMove(ev);
        }
        QCOMPARE(s.count("move"), 5);  // sent back each time all the same
        QCOMPARE(s.count("kickServer"), 0);
    }

    void guardDoesNotFightAnotherMoverForEver()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        s.addClient(6, "AFK bot", 10, true);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule m;
        const auto dragIn = [&] {
            ClientMoveEvent ev = s.enter(tab, 5, 10, 20);
            ev.kind = ClientMoveEvent::Moved;
            ev.moverId = 6;
            m.onClientMove(ev);
        };
        for (int i = 0; i < 25; ++i)
            dragIn();
        QCOMPARE(s.count("move"), 10);
        QCOMPARE(s.printed.size(), 1);
        QVERIFY2(s.lastLine().contains("Guest") && s.lastLine().contains("Room"), qPrintable(s.lastLine()));
        // the pause ends by itself: whoever is still in the channel is moved then
        QTimer* later = nullptr;
        for (QTimer* t : m.findChildren<QTimer*>())
            if (t->isActive()) {
                QVERIFY(!later);
                later = t;
            }
        QVERIFY(later);
        QVERIFY(later->interval() >= 30000);
        s.addClient(7, "Other", 10);
        m.onClientMove(s.enter(tab, 7, 10, 20));  // everybody else as before
        QCOMPARE(s.count("move"), 11);
        later->start(0);  // (Windows may also fire it a little before the pause is over)
        QTRY_COMPARE(s.count("move"), 12);
        QCOMPARE(s.targets("move").last(), uint64(5));  // the guest
    }

    void guardForgetsThePauseOfSomebodyIBroughtIn()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule m;
        for (int i = 0; i < 11; ++i)
            m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 10);
        ClientMoveEvent ev = s.enter(tab, 5, 10, 20);  // during the pause I drag them in myself: they may stay
        ev.kind = ClientMoveEvent::Moved;
        ev.moverId = 1;
        m.onClientMove(ev);
        for (QTimer* t : m.findChildren<QTimer*>())
            t->start(0);
        QTest::qWait(50);
        QCOMPARE(s.count("move"), 10);
    }

    void waitingForThePauseIsNoNewJoin()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        GuardRule r = moveBackRule();
        r.escalate = true;
        r.escalateCount = 11;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        for (int i = 0; i < 11; ++i)
            m.onClientMove(s.enter(tab, 5, 10, 20));
        for (QTimer* t : m.findChildren<QTimer*>())
            t->start(0);
        QTRY_COMPARE(s.count("move"), 11);
        QCOMPARE(s.count("kickServer"), 0);
    }

    void aPauseEndsWithTheConnection()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule m;
        for (int i = 0; i < 11; ++i)
            m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 10);
        m.onConnectStatusChange(tab, STATUS_DISCONNECTED, 0);
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 11);
    }

    void refusedServerKickStillMovesThemOut()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        GuardRule r = moveBackRule();
        r.escalate = true;
        r.escalateCount = 1;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 1);
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("kickServer"), 1);
        QCOMPARE(s.count("move"), 1);
        s.answer("kickServer", ERROR_permissions_client_insufficient, "insufficient client permissions");
        QCOMPARE(s.count("move"), 2);
        QCOMPARE(s.printed.size(), 1);  // and I am told that the kick does not work
        QVERIFY2(s.lastLine().contains("insufficient client permissions"), qPrintable(s.lastLine()));
    }

    void refusedMoveBackGoesToTheDefaultChannel()
    {
        // they came from a temporary channel, which is gone as soon as its last client left it
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 30);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule m;
        QList<uint64> to;
        s.onMove = [&](anyID, uint64 channel) { to << channel; };
        m.onClientMove(s.enter(tab, 5, 30, 20));
        QCOMPARE(to, QList<uint64>{30});
        QCOMPARE(s.answer("move", ERROR_channel_invalid_id, "invalid channelID"), 2);  // both refused
        QCOMPARE(to, (QList<uint64>{30, 10}));
        QCOMPARE(s.printed.size(), 1);  // said once, about the last try
        QVERIFY2(s.lastLine().contains("Lobby"), qPrintable(s.lastLine()));
        QCOMPARE(s.answer("move"), 0);
    }

    void myOtherTabIsMineWhileItConnects()
    {
        // tab 1 guards the channel tab 2 (another identity) arrives in; tab 2 is not "established" yet
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 20);
        const uint64 second = s.addTab(2, 20, "Me too");
        s.tabs[second].status = STATUS_CONNECTION_ESTABLISHING;
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule m;
        m.onClientMove(s.enter(tab, 2, 0, 20));
        QCOMPARE(s.count("move"), 0);
        QVERIFY(!prot::myConnections().sameServer(tab).contains(second));  // (but it cannot enforce anything yet)
        s.addClient(5, "Guest", 0);
        m.onClientMove(s.enter(tab, 5, 0, 20));
        QCOMPARE(s.count("move"), 1);
    }

    void refusedServerKickMutesNobodyWhoLeft()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        GuardRule r = moveBackRule();
        r.action = GuardAction::MuteLocal;
        r.escalate = true;
        r.escalateCount = 1;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        for (int i = 0; i < 2; ++i) {
            m.onClientMove(s.enter(tab, 5, 10, 20));
            m.onClientMove(s.enter(tab, 5, 20, 10));
        }
        QCOMPARE(s.count("kickServer"), 1);
        const int muted = s.count("mute");
        s.answer("kickServer", ERROR_permissions_client_insufficient, "insufficient client permissions");
        QCOMPARE(s.count("mute"), muted);
    }

    void refusedServerKickIsNotLoggedAsOne()
    {
        QTemporaryDir logs;
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        GuardRule r = moveBackRule();
        r.escalate = true;
        r.escalateCount = 1;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        Logger::init(logs.path());
        for (int i = 0; i < 2; ++i)
            m.onClientMove(s.enter(tab, 5, 10, 20));
        s.answer("kickServer", ERROR_permissions_client_insufficient, "insufficient client permissions");
        Logger::shutdown();
        const QString log = readLogs(logs.path());
        QVERIFY2(log.contains("Guest kept joining Room"), qPrintable(log));
        QVERIFY2(!log.contains("kicked from the server"), qPrintable(log));
    }

    void guardReachesSomebodyOutOfView()
    {
        // moved out into a channel this tab does not see: the message is still for them, but not for a newcomer with their id
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
        g.floodProtection = true;
        g.floodIntervalMs = 500;
        g.save(Plugin::instance().settings());
        for (anyID id : {5, 6, 7})
            s.addClient(id, "Guest", 10);
        GuardRule r = moveBackRule();
        r.message.enabled = true;
        r.message.kind = NotifyAction::Message;
        r.message.text = "Not here";
        r.escalate = true;
        r.escalateCount = 1;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 1);
        QCOMPARE(s.count("message"), 0);  // paced
        s.clients.remove(5);
        QTRY_COMPARE(s.targets("message"), QList<uint64>{5});
        s.answer("message", ERROR_client_invalid_id, "invalid clientID");  // they had left the server after all: nothing to report
        QVERIFY(!s.printedContains("could not send"));
        m.onClientMove(s.enter(tab, 6, 10, 20));
        QTRY_COMPARE(s.count("move"), 2);
        s.clients[6].uid = "Somebody else";
        QTest::qWait(1000);
        QCOMPARE(s.count("message"), 1);
        // the same for the kick after they came back too often
        m.onClientMove(s.enter(tab, 7, 10, 20));
        m.onClientMove(s.enter(tab, 7, 10, 20));
        s.clients.remove(7);
        QTRY_COMPARE(s.targets("kickServer"), QList<uint64>{7});
    }

    void stayAwayLeavesTheAfkChannelAlone()
    {
        // Away moves me there: whoever else is away must not be thrown out by my computer
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 20);
        s.addClient(5, "Guest", 10);
        StayAwayConfig c = StayAwayModule::config();
        c.enabled = true;
        c.rule = moveBackRule();
        StayAwayModule::saveConfig(c);
        AwayModule::setAfkChannel("S1", 20);
        StayAwayModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 0);
        AwayModule::setAfkChannel("S1", 30);
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 1);
    }

    // ---- "Mute locally" of the two guards
    void muteGoesAlongFromOneGuardToTheOther()
    {
        Mutes t;
        for (uint64 channel : {30, 20, 40, 30, 20, 30}) {
            t.go(channel);
            QVERIFY2(t.muted(), qPrintable(QString::number(channel)));
        }
        t.go(10);
        QVERIFY(!t.muted());
        t.setMuted(true);  // my own mute stays, wherever they go
        for (uint64 channel : {30, 20, 10}) {
            t.go(channel);
            QVERIFY2(t.muted(), qPrintable(QString::number(channel)));
        }
    }
    void muteMadeByHandLaterStays()
    {
        for (uint64 channel : {20, 30}) {
            Mutes t;
            t.go(channel);
            t.setMuted(true);  // TeamSpeak tells of the mute
            QVERIFY(t.muted());
            t.setMuted(false);
            t.setMuted(true);
            t.go(10);
            QVERIFY2(t.muted(), qPrintable(QString::number(channel)));
        }
    }
    void muteEndsWhenSomebodyIsTrusted()
    {
        for (uint64 channel : {20, 30}) {
            Mutes t;
            t.go(channel);
            QVERIFY(t.muted());
            Plugin::instance().trusted().addClient("Another", "Another");
            QVERIFY(t.muted());
            Plugin::instance().trusted().addClient(t.s.clients[5].uid, "Guest");
            QVERIFY2(!t.muted(), qPrintable(QString::number(channel)));
        }
    }

    void muteEndsWhereStayAwayStops()
    {
        for (const bool ownRule : {false, true}) {
            Mutes t;
            t.go(20);
            QVERIFY(t.muted());
            if (ownRule) {  // the channel gets an Anti Channel Join rule, which takes over
                AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
                emit Hub::instance().protectionSettingsChanged();
            } else {  // it becomes the AFK channel
                AwayModule::setAfkChannel("S1", 20);
                AwayModule::save(AwayModule::loadAway(), AwayModule::loadReply());
            }
            QVERIFY2(!t.muted(), ownRule ? "rule" : "AFK channel");
        }
    }
    void muteEndsWithATrustedGroup()
    {
        for (uint64 channel : {20, 30}) {
            Mutes t;
            Plugin::instance().trusted().setServerGroups("S1", {77});
            t.go(channel);
            QVERIFY(t.muted());
            t.setMuted(true);  // an update without news
            QVERIFY(t.muted());
            t.s.clients[5].texts[CLIENT_SERVERGROUPS] = "8,77";
            t.stayAway.onClientUpdated(t.tab, 5);
            t.rules.onClientUpdated(t.tab, 5);
            QVERIFY2(!t.muted(), qPrintable(QString::number(channel)));
        }
    }
    void muteComesBackWithTheView()
    {
        // TeamSpeak drops a temporary mute with a client who goes out of view (seen in 3.6.2)
        Mutes t;
        const auto view = [&t](uint64 from, uint64 to) {
            if (!to)
                t.s.muted.remove(5);
            ClientMoveEvent ev = t.s.enter(t.tab, 5, from, to);
            ev.kind = ClientMoveEvent::Subscription;
            t.stayAway.onClientMove(ev);
            t.rules.onClientMove(ev);
            t.stayAway.onClientUpdated(t.tab, 5);
            t.rules.onClientUpdated(t.tab, 5);
            QTest::qWait(10);
        };
        t.go(30);
        t.setMuted(true);  // TeamSpeak tells of the mute
        view(30, 0);
        view(0, 30);
        QVERIFY(t.muted());
        t.go(10);
        QVERIFY(!t.muted());
        t.go(30);
        t.setMuted(true);
        t.setMuted(false);  // by hand: nothing of ours to bring back
        view(30, 0);
        view(0, 30);
        QVERIFY(!t.muted());
    }

    void followAnotherOneOnTheWay()
    {
        // Follow A sends me to Room; before I arrive I choose Follow on B, who is in Other
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "A", 20);
        s.addClient(6, "B", 30);
        FollowModule m;
        m.menuItems().first().handler(tab, 5);
        m.menuItems().first().handler(tab, 6);
        QCOMPARE(s.targets("moveMe"), (QList<uint64>{20, 30}));
        m.onClientMove(s.enter(tab, 1, 10, 20));
        m.onClientMove(s.enter(tab, 1, 20, 30));
        QVERIFY(!s.printedContains("Stopped following B"));
        m.onClientMove(s.enter(tab, 6, 30, 10));
        QCOMPARE(s.targets("moveMe"), (QList<uint64>{20, 30, 10}));
    }
    void followSomebodyElseAfterUnfollowOnTheWay()
    {
        for (const bool refused : {false, true}) {
            FakeServer s;
            standardChannels(s);
            const uint64 tab = s.addTab(1, 10);
            s.addClient(5, "A", 20);
            s.addClient(6, "B", 30);
            FollowModule m;
            m.menuItems().first().handler(tab, 5);
            m.menuItems().first().handler(tab, 5);  // Unfollow, still on my way to Room
            if (refused)
                s.answer("moveMe", ERROR_channel_maxclients_reached, "full");
            m.menuItems().first().handler(tab, 6);
            if (!refused)
                m.onClientMove(s.enter(tab, 1, 10, 20));
            m.onClientMove(s.enter(tab, 1, refused ? 10 : 20, 30));
            QVERIFY(!s.printedContains("Stopped following B"));
            m.onClientMove(s.enter(tab, 1, 30, 20));  // but now I go there myself
            QVERIFY(s.printedContains("Stopped following B"));
        }
    }

    // ---- Anti Move
    void movedTwiceInARowGoesHome()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(6, "Admin", 10);
        AntiMoveConfig c = AntiMoveModule::config();
        c.enabled = true;
        AntiMoveModule::saveConfig(c);
        AntiMoveModule m;
        const auto dragMe = [&](uint64 from, uint64 to) {
            ClientMoveEvent ev = s.enter(tab, 1, from, to);
            ev.kind = ClientMoveEvent::Moved;
            ev.moverId = 6;
            ev.moverName = "Admin";
            m.onClientMove(ev);
        };
        dragMe(10, 20);
        dragMe(20, 30);  // again before I am back
        QCOMPARE(s.targets("moveMe"), (QList<uint64>{10, 10}));
        m.onClientMove(s.enter(tab, 1, 30, 10));  // back
        s.answer("moveMe", ERROR_channel_already_in, "already member of channel");
        QVERIFY2(s.printed.isEmpty(), qPrintable(s.lastLine()));
        // I go somewhere myself: that is where I belong now
        m.onClientMove(s.enter(tab, 1, 10, 20));
        s.sent.clear();
        dragMe(20, 30);
        QCOMPARE(s.targets("moveMe"), QList<uint64>{20});
    }

    void putBackByTheMoverIsNoAttack()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(6, "Admin", 10);
        AntiMoveConfig c = AntiMoveModule::config();
        c.enabled = true;
        AntiMoveModule::saveConfig(c);
        AntiMoveModule m;
        const auto dragMe = [&](uint64 from, uint64 to) {
            ClientMoveEvent ev = s.enter(tab, 1, from, to);
            ev.kind = ClientMoveEvent::Moved;
            ev.moverId = 6;
            ev.moverName = "Admin";
            m.onClientMove(ev);
        };
        dragMe(10, 20);
        const int before = s.sent.size();
        dragMe(20, 10);  // before my own return: nothing left to do, and nothing to tell them
        QCOMPARE(s.sent.size(), before);
    }

    void aReturnThatNeverHappenedIsForgotten()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(6, "Admin", 10);
        s.addClient(7, "Friend", 10);
        AntiMoveConfig c = AntiMoveModule::config();
        c.enabled = true;
        AntiMoveModule::saveConfig(c);
        AntiMoveModule::saveAllowedChannels("S1", {});
        AntiMoveModule m;
        const auto dragMe = [&](uint64 from, uint64 to, anyID mover) {
            ClientMoveEvent ev = s.enter(tab, 1, from, to);
            ev.kind = ClientMoveEvent::Moved;
            ev.moverId = mover;
            ev.moverName = s.clients[mover].nick;
            m.onClientMove(ev);
        };
        dragMe(10, 20, 6);  // (the answer to this return never comes)
        AntiMoveModule::saveAllowedChannels("S1", {20, 30});  // moves I accept
        dragMe(20, 30, 7);
        dragMe(30, 20, 7);
        AntiMoveModule::saveAllowedChannels("S1", {});
        s.sent.clear();
        dragMe(20, 30, 6);
        QCOMPARE(s.targets("moveMe"), QList<uint64>{20});  // where I was last, not where I was at first
    }

    // ---- Channel Notifier
    void leavingIsToldWithTheNameOfToday()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.tabs[tab].subscribed = {20};
        s.addClient(5, "Anna", 10);
        NotifierRule r;
        r.sound = false;
        r.onLeave = true;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        s.clients[5].nick = "Berta";
        ClientMoveEvent ev = s.enter(tab, 5, 20, 20);
        ev.newChannel = 0;
        m.onClientMove(ev);
        QCOMPARE(s.lastLine(), QString("Notifier: Berta left Room."));
    }

    void notifierKeepsQuietWhileAnyOfMyTabsIsInTheChannel()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 watching = s.addTab(1, 10);  // the lowest tab reports; it only sees the channel
        s.addTab(2, 20, "Me too");                // this one sits in it
        s.tabs[watching].subscribed = {20};
        s.addClient(5, "Guest", 10);
        NotifierRule r;
        r.sound = false;
        r.skipWhenInChannel = true;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        m.onClientMove(s.enter(watching, 5, 10, 20));
        QVERIFY2(s.printed.isEmpty(), qPrintable(s.lastLine()));
        s.clients[2].channel = 30;  // my other tab left: now I want to know
        m.onClientMove(s.enter(watching, 5, 10, 20));
        QCOMPARE(s.printed, QStringList{"Notifier: Guest joined Room."});
    }

    void namesAreNoBBCodeInDoasChatLines()
    {
        // a nickname with a link would be a link inside a line that carries DOA's name
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.tabs[tab].subscribed = {20};
        s.addClient(5, "[url=x.io]Click[/url]", 10);
        NotifierRule r;
        r.sound = false;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.printed.size(), 1);
        QVERIFY2(!s.lastLine().contains("[url") && !s.lastLine().contains("[/url"), qPrintable(s.lastLine()));
        QVERIFY(s.lastLine().contains("Click"));
        s.addClient(6, "[TS] Guest [::1]", 10);  // other brackets stay as they look
        m.onClientMove(s.enter(tab, 6, 10, 20));
        QCOMPARE(s.lastLine().remove(QChar(0x200B)), QString("Notifier: [TS] Guest [::1] joined Room."));
    }

    void notifierReadsNobodyCompletely()
    {
        // subscribing to all channels sends one event for everybody there
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        for (anyID c = 100; c < 150; ++c)
            s.addClient(c, QString("Guest %1").arg(c), 20);
        NotifierModule m;
        const auto subscribed = [&](anyID c) {
            ClientMoveEvent ev = s.enter(tab, c, 0, 20);
            ev.kind = ClientMoveEvent::Subscription;
            m.onClientMove(ev);
        };
        subscribed(100);  // the first event looks at everybody once
        QVERIFY2(s.clientReads <= 51 * 3, qPrintable(QString::number(s.clientReads)));
        s.clientReads = 0;
        subscribed(101);
        QVERIFY2(s.clientReads <= 2, qPrintable(QString::number(s.clientReads)));
    }

    void kickOldSelfReadsNobodyWhileOff()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        for (anyID c = 100; c < 150; ++c)
            s.addClient(c, "Guest", 20);
        KickOldSelfModule m;
        s.clientReads = 0;
        m.onConnectStatusChange(tab, STATUS_CONNECTION_ESTABLISHED, 0);
        QCOMPARE(s.clientReads, 0);
    }

    void onlyAnOldConnectionIsKicked()
    {
        const auto fire = [](QObject& m, int times) {  // the waits of the module, without waiting
            for (int i = 0; i < times; ++i) {
                for (QTimer* t : m.findChildren<QTimer*>())
                    if (t->isActive())
                        t->start(0);
                QTest::qWait(5);
            }
        };
        KickOldSelfConfig c;
        c.mode = KickOldSelfConfig::Automatic;
        FakeServer s;
        standardChannels(s);
        c.save();
        const uint64 first = s.addTab(1, 10), second = s.addTab(2, 10, "Me too");
        s.clients[1].uid = s.clients[2].uid = "uid-me";
        // my first tab is on the server but still loading, and does not know its client yet: never the "old" one
        s.tabs[first].status = STATUS_CONNECTED;
        s.tabs[first].me = 0;
        KickOldSelfModule m;
        m.onConnectStatusChange(second, STATUS_CONNECTION_ESTABLISHED, 0);
        fire(m, 15);
        QCOMPARE(s.count("kickServer"), 0);
        // a tab that tries to reach some other server is on no server: nothing waits for it
        s.tabs[first].status = STATUS_CONNECTING;
        m.onConnectStatusChange(second, STATUS_CONNECTION_ESTABLISHED, 0);
        fire(m, 1);
        QCOMPARE(s.targets("kickServer"), QList<uint64>{1});
    }

    void groupChangeUsesTheDatabaseIdOfNow()
    {
        // the tab reconnected to another server while the dialog was open; there my client id is the same
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        GroupToggleModule m;
        FakeServer::onDialog("doa_group_id", [&](QWidget* w) {
            s.clients[1].db = 77;
            w->findChild<QLineEdit*>("id")->setText("9");
            click(w, "ok");
        });
        m.menuItems().first().handler(tab, 1);
        QCOMPARE(s.targets("groupAdd"), QList<uint64>{77});
        QCOMPARE(s.of("groupAdd").first().more, QString("9"));
    }

    void notifierSendsNoMessageToQueryClients()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.tabs[tab].subscribed = {20};
        s.addClient(5, "serveradmin", 10, true);
        s.addClient(6, "Guest", 10);
        NotifierRule r;
        r.sound = false;
        r.messageJoiner.enabled = true;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.printed.size(), 1);  // I still hear about it
        QCOMPARE(s.count("message"), 0);
        m.onClientMove(s.enter(tab, 6, 10, 20));
        QCOMPARE(s.targets("message"), QList<uint64>{6});
    }

    void notifierReportsOneJoinAndOneLeavePerMinute()
    {
        // as the note on its page says
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.tabs[tab].subscribed = {20};
        s.addClient(5, "Guest", 10);
        NotifierRule r;
        r.sound = false;
        r.onLeave = true;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        for (int i = 0; i < 3; ++i) {
            m.onClientMove(s.enter(tab, 5, 10, 20));
            m.onClientMove(s.enter(tab, 5, 20, 10));
        }
        QCOMPARE(s.printed.size(), 2);
        QVERIFY2(s.printed.first().contains("joined") && s.printed.last().contains("left"), qPrintable(s.printed.join('|')));
    }

    void disabledNotifierRuleIsSilent()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.tabs[tab].subscribed = {20};
        s.addClient(5, "Guest", 10);
        NotifierRule r;
        r.enabled = false;
        r.onLeave = true;
        NotifierModule::saveRules("S1", {{20, r}});
        NotifierModule m;
        m.onClientMove(s.enter(tab, 5, 10, 20));
        m.onClientMove(s.enter(tab, 5, 20, 30));
        QVERIFY(s.printed.isEmpty());
        QVERIFY(s.sent.isEmpty());
    }

    // ---- Stay Away and a channel's own Anti Channel Join rule
    void stayAwayDefersOnlyToAWorkingAntiChannelJoin()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 20);
        s.addClient(5, "Guest", 10);
        s.addClient(6, "Second", 10);
        StayAwayConfig c;
        c.enabled = true;
        c.rule = moveBackRule();
        StayAwayModule::saveConfig(c);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        AntiChannelJoinModule join;
        join.init();
        StayAwayModule away;
        away.onClientMove(s.enter(tab, 5, 10, 20));
        QCOMPARE(s.count("move"), 0);  // the channel's own rule does it
        join.setDisabledByGuard("test");
        away.onClientMove(s.enter(tab, 6, 10, 20));
        QCOMPARE(s.targets("move"), QList<uint64>{6});  // nobody else guards the channel now
    }

    // ---- no place to move someone to
    void nowhereToMoveNamesBothReasons()
    {
        FakeServer s;
        s.addChannel(20, "Room");  // TeamSpeak shows no default channel
        const uint64 tab = s.addTab(1, 20);
        s.addClient(5, "Guest", 0);
        GuardRule r = moveBackRule();
        r.action = GuardAction::MoveDefault;
        AntiChannelJoinModule::saveRules("S1", {{20, r}});
        AntiChannelJoinModule m;
        m.onClientMove(s.enter(tab, 5, 0, 20));
        QCOMPARE(s.count("move"), 0);
        QVERIFY2(s.lastLine().contains("no default channel"), qPrintable(s.lastLine()));
        QVERIFY2(!s.lastLine().contains("is the protected channel"), qPrintable(s.lastLine()));
    }

    // ---- Return to Last Channel
    void secondPasswordErrorIsNotSilent()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 a = s.addTab(1, 20);
        const uint64 b = s.addTab(2, 20, "Me too");
        LastChannelModule m;
        m.onClientMove(s.enter(a, 1, 20, 10));
        m.onClientMove(s.enter(b, 2, 20, 10));
        const auto goBack = [&](uint64 tab) {
            s.current = tab;
            m.onHotkey("doa_last_channel");
            m.onServerError(FakeServer::answerOf(s.of("moveMe").last(), ERROR_channel_invalid_password, "invalid channel password"));
        };
        bool asked = false;
        FakeServer::onDialog("doa_password", [&](QWidget* w) {
            asked = true;
            goBack(b);  // the other tab needs a password too while this dialog is open
            click(w, "cancel");
        });
        goBack(a);
        QTRY_VERIFY(asked);
        QTRY_VERIFY(!FakeServer::window("doa_password"));
        QCOMPARE(s.printedTabs, QList<uint64>{b});
        QVERIFY2(s.lastLine().contains("Room"), qPrintable(s.lastLine()));
        QTest::qWait(20);
        // a later one asks again
        bool askedAgain = false;
        FakeServer::onDialog("doa_password", [&](QWidget* w) {
            askedAgain = true;
            w->findChild<QLineEdit*>("password")->setText("pw");
            click(w, "ok");
        });
        goBack(b);
        QTRY_VERIFY(askedAgain);
        QTRY_COMPARE(s.of("moveMe").last().text, QString("pw"));
    }

    void disabledLastChannelModuleAsksNothing()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 20);
        LastChannelModule m;
        m.onClientMove(s.enter(tab, 1, 20, 10));
        m.onHotkey("doa_last_channel");
        bool asked = false;
        FakeServer::onDialog("doa_password", [&](QWidget* w) {
            asked = true;
            click(w, "cancel");
        });
        m.onServerError(FakeServer::answerOf(s.of("moveMe").last(), ERROR_channel_invalid_password, "invalid channel password"));
        m.setDisabledByGuard("test");  // before the queued question
        QTest::qWait(60);
        QVERIFY(!asked);
    }

    // ---- the spam rules are kept until the settings change
    void changedSpamSettingsApplyAtOnce()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        SpamConfig c;
        c.enabled = true;
        c.noteInChat = false;
        c.privateMsgs.blockedWords = QStringList{"casino"};
        SpamBlockerModule::saveConfig(c);
        SpamBlockerModule m;
        const auto blocked = [&](const QString& text) { return m.filterText(tab, TextMessageTarget_CLIENT, 5, "Guest", "uid-5", text); };
        QVERIFY(blocked("best CASINO"));
        QVERIFY(!blocked("best poker"));
        c.privateMsgs.blockedWords = QStringList{"poker"};
        SpamBlockerModule::saveConfig(c);
        QVERIFY(blocked("the best poker"));
        QVERIFY(!blocked("the best casino"));
        c.enabled = false;
        SpamBlockerModule::saveConfig(c);
        QVERIFY(!blocked("a poker"));
        SpamBlockerModule::clearRecentlyBlocked();
    }

    // ---- recreated channels while the settings window is open
    void recreatedChannelsKeepTheirRulesWithTheSettingsOpen()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}});
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);
        backup.onChannelDeleted(tab, 20, 1, "Me");
        s.channels.remove(20);
        QCOMPARE(backup.deleted("S1").size(), 1);

        SettingsWindow::registerPage({QStringLiteral("antichanneljoin"), QStringLiteral("Anti Channel Join"), [] { return new AntiChannelJoinPage; }});
        SettingsWindow::showPage(QStringLiteral("antichanneljoin"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        QVERIFY(w);

        QVERIFY(backup.recreate(tab, {ChannelBackupModule::key(backup.deleted("S1").first())}, false));
        QTRY_COMPARE(s.count("createChannel"), 1);
        s.addChannel(50, "Room");
        backup.onChannelCreated(tab, 50, 0, 1);
        QTRY_VERIFY(!backup.recreating());
        QCOMPARE(AntiChannelJoinModule::rules("S1").keys(), QList<uint64>{50});

        w->findChild<QPushButton*>(QStringLiteral("ok"))->click();  // the page must not write the old ids back
        QTRY_VERIFY(!w);
        QCOMPARE(AntiChannelJoinModule::rules("S1").keys(), QList<uint64>{50});
        QVERIFY(AntiChannelJoinModule::rule("S1", 50).enabled);
        backup.shutdown();
    }

    void unappliedEditsFollowRecreatedChannelsToo()
    {
        // the settings window is open with edits not applied yet when the channels come back: every id on its pages
        // follows, and nothing typed is lost - on those pages or on any other
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        GuardRule toRoom = moveBackRule();
        toRoom.action = GuardAction::MoveTo;
        toRoom.targetChannel = 20;
        AntiChannelJoinModule::saveRules("S1", {{30, toRoom}});
        AntiMoveModule::saveAllowedChannels("S1", {20});
        AwayModule::setAfkChannel("S1", 20);
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);

        registerChannelPages();
        for (const char* page : {"general", "antimove", "away", "notifier", "antichanneljoin"})
            SettingsWindow::showPage(QLatin1String(page));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        QVERIFY(w);
        w->findChild<QCheckBox*>("floodProtection")->setChecked(true);
        auto* join = w->findChild<AntiChannelJoinPage*>();
        auto* joinChannels = join->findChild<QListWidget*>("channels");
        joinChannels->setCurrentRow(rowOf(joinChannels, 20));  // a new rule for Room
        join->findChild<QCheckBox*>("ruleEnabled")->setChecked(true);
        join->findChild<QLineEdit*>("kickReason")->setText("mine");
        auto* notify = w->findChild<NotifierPage*>();
        auto* notifyChannels = notify->findChild<QListWidget*>("channels");
        notifyChannels->setCurrentRow(rowOf(notifyChannels, 20));
        notify->findChild<QCheckBox*>("ruleEnabled")->setChecked(true);
        notify->findChild<QCheckBox*>("onLeave")->setChecked(true);

        s.channels.remove(20);
        backup.onChannelDeleted(tab, 20, 1, "Me");
        QVERIFY(backup.recreate(tab, {ChannelBackupModule::key(backup.deleted("S1").first())}, false));
        QTRY_COMPARE(s.count("createChannel"), 1);
        s.addChannel(50, "Room");
        backup.onChannelCreated(tab, 50, 0, 1);
        QTRY_VERIFY(!backup.recreating());

        QVERIFY(w->findChild<QCheckBox*>("floodProtection")->isChecked());
        QCOMPARE(rowOf(joinChannels, 20), -1);
        QCOMPARE(joinChannels->currentRow(), rowOf(joinChannels, 50));  // still the channel being edited
        QCOMPARE(join->findChild<QLineEdit*>("kickReason")->text(), QString("mine"));
        w->findChild<QPushButton*>(QStringLiteral("ok"))->click();
        QTRY_VERIFY(!w);
        const QMap<uint64, GuardRule> rules = AntiChannelJoinModule::rules("S1");
        QCOMPARE(rules.keys(), (QList<uint64>{30, 50}));
        QCOMPARE(rules.value(50).kickReason, QString("mine"));
        QCOMPARE(rules.value(30).targetChannel, uint64(50));
        QCOMPARE(NotifierModule::rules("S1").keys(), QList<uint64>{50});
        QVERIFY(NotifierModule::rules("S1").value(50).onLeave);
        QCOMPARE(AntiMoveModule::allowedChannels("S1"), QList<uint64>{50});
        QCOMPARE(AwayModule::afkChannel("S1"), uint64(50));
        QVERIFY(GeneralSettings::load(Plugin::instance().settings()).floodProtection);
        backup.shutdown();
    }

    void recreatedChannelsAreRememberedWhenThePluginStops()
    {
        // TeamSpeak is closed in the middle of "Undo Delete All Channels": the channels created so far are no longer in
        // the list of deleted ones, and their rules follow (nobody would know the new ids later)
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        AntiChannelJoinModule::saveRules("S1", {{20, moveBackRule()}, {30, moveBackRule()}});
        {
            ChannelBackupModule backup;
            backup.init();
            backup.backupNow(tab, 20);
            QStringList keys;
            for (uint64 id : {20, 30}) {
                backup.onChannelDeleted(tab, id, 1, "Me");
                s.channels.remove(id);
            }
            for (const ChannelSnapshot& c : backup.deleted("S1"))
                keys << ChannelBackupModule::key(c);
            QCOMPARE(keys.size(), 2);
            QVERIFY(backup.recreate(tab, keys, true));
            QTRY_COMPARE(s.count("createChannel"), 1);
            const QString first = s.of("createChannel").first().text;
            s.addChannel(50, first);
            backup.onChannelCreated(tab, 50, 0, 1);
            QTRY_COMPARE(s.count("createChannel"), 2);  // the second one is on its way
            const int sent = s.sent.size(), said = s.printed.size();
            backup.shutdown();
            QCOMPARE(s.sent.size(), sent);  // nothing more is asked of the server
            QCOMPARE(s.printed.size(), said);
            const uint64 gone = first == "Room" ? 20 : 30, left = first == "Room" ? 30 : 20;
            QCOMPARE(AntiChannelJoinModule::rules("S1").keys(), (left < 50 ? QList<uint64>{left, 50} : QList<uint64>{50, left}));
            QVERIFY(!AntiChannelJoinModule::rules("S1").contains(gone));
        }
        ChannelBackupModule again;
        again.init();
        QCOMPARE(again.deleted("S1").size(), 1);  // (read from the file)
        again.shutdown();
    }

    void occupantsComeBackWithTheChannelPassword()
    {
        FakeServer s;
        standardChannels(s);
        s.channels[20].password = true;
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 20);
        ChannelBackupModule backup;
        backup.init();
        backup.backupNow(tab, 20);
        s.channels.remove(20);
        backup.onChannelDeleted(tab, 20, 1, "Me");
        s.clients[5].channel = 10;
        FakeServer::onDialog("doa_password", [&](QWidget* w) {
            w->findChild<QLineEdit*>("password")->setText("secret");
            click(w, "ok");
        });
        QVERIFY(backup.recreate(tab, {ChannelBackupModule::key(backup.deleted("S1").first())}, true));
        QTRY_COMPARE(s.count("createChannel"), 1);
        s.addChannel(50, "Room", false, true);
        backup.onChannelCreated(tab, 50, 0, 1);
        QTRY_COMPARE(s.count("move"), 1);
        QCOMPARE(s.of("move").first().text, QString("secret"));
        backup.shutdown();
    }

    void settingsOfADeletedChannelSurviveOk()
    {
        // Delete All Channels, then OK in the settings for some other reason, then Undo: the pages of Anti Move and Away
        // must not have dropped the channel they do not find any more
        FakeServer s;
        standardChannels(s);
        s.addTab(1, 10);
        AntiMoveModule::saveAllowedChannels("S1", {20, 30});
        AwayModule::setAfkChannel("S1", 20);
        s.channels.remove(20);
        registerChannelPages();
        for (const char* page : {"antimove", "away"})
            SettingsWindow::showPage(QLatin1String(page));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        w->findChild<QPushButton*>(QStringLiteral("apply"))->click();
        QList<uint64> allowed = AntiMoveModule::allowedChannels("S1");
        std::sort(allowed.begin(), allowed.end());
        QCOMPARE(allowed, (QList<uint64>{20, 30}));
        QCOMPARE(AwayModule::afkChannel("S1"), uint64(20));
        // the user can still take it out
        auto* list = w->findChild<AntiMovePage*>()->findChild<QWidget*>("allowedChannels")->findChild<QListWidget*>();
        QVERIFY(rowOf(list, 20) >= 0);
        list->item(rowOf(list, 20))->setCheckState(Qt::Unchecked);
        w->findChild<QComboBox*>("afkChannel")->setCurrentIndex(0);
        w->findChild<QPushButton*>(QStringLiteral("ok"))->click();
        QCOMPARE(AntiMoveModule::allowedChannels("S1"), QList<uint64>{30});
        QCOMPARE(AwayModule::afkChannel("S1"), uint64(0));
    }

    // ---- settings pages
    void kickOldSelfReasonIsLimited()
    {
        FakeServer s;
        GeneralPage page;
        auto* reason = page.findChild<QLineEdit*>("kickOldSelfReason");
        QVERIFY(reason);
        QCOMPARE(reason->maxLength(), int(TS3_MAX_SIZE_REASON_MESSAGE));
    }

    void theGeneralPageSaysWhoseProgramThisIs()
    {
        // the copyright line, the license in a few words, and where the source is
        FakeServer s;
        GeneralPage page;
        auto* about = page.findChild<QLabel*>("about");
        QVERIFY(about);
        const QString text = about->text();
        for (const char* part : {"DOA Plugin for TeamSpeak 3 v" PLUGIN_VERSION, "Copyright (C) 2026, 2027 Hüseyin Yamakoğlu", "https://www.gnu.org/licenses/gpl-3.0.html"})
            QVERIFY2(text.contains(QString::fromUtf8(part)), part);
        QCOMPARE(QTextDocumentFragment::fromHtml(text).toPlainText().section('\n', -1), QString("Licensed under GNU GPL 3.0"));
        QVERIFY(about->openExternalLinks());
        for (const QLabel* label : page.findChildren<QLabel*>())
            QVERIFY2(!label->text().contains('@'), qPrintable(label->text()));  // no e-mail address in the program
        QVERIFY(!QString(PLUGIN_DESCRIPTION).contains("admin", Qt::CaseInsensitive));  // it is for everybody
        // the developer's site, the source code and the developer on GitHub are buttons, one below the other
        auto *site = page.findChild<QPushButton*>("site"), *profile = page.findChild<QPushButton*>("profile"), *source = page.findChild<QPushButton*>("sourceCode");
        QVERIFY(site && profile && source);
        QCOMPARE(profile->text(), QString::fromUtf8("Hüseyin [YMK]"));
        QCOMPARE(site->text(), QString("My Projects"));
        QCOMPARE(source->text(), QString("DOA Plugin for TeamSpeak 3"));
        QVERIFY(!site->icon().isNull());
        page.resize(900, 1200);
        page.show();
        QVERIFY(source->geometry().top() > site->geometry().bottom());
        QVERIFY(profile->geometry().top() > source->geometry().bottom());
        QCOMPARE(source->width(), site->width());
        QCOMPARE(profile->width(), site->width());
        QVERIFY(site->width() < about->width());
        // GitHub's mark in the color of the button's text, also when the theme changes while the page is open
        const auto markColor = [](const QPushButton* button, QIcon::Mode mode) {
            const QImage mark = button->icon().pixmap(button->iconSize(), mode).toImage();
            QColor most(0, 0, 0, 0);
            for (int y = 0; y < mark.height(); ++y)
                for (int x = 0; x < mark.width(); ++x)
                    if (mark.pixelColor(x, y).alpha() > most.alpha())
                        most = mark.pixelColor(x, y);
            return most;
        };
        for (const QPushButton* button : {profile, source}) {
            QCOMPARE(button->iconSize(), site->iconSize());
            QCOMPARE(markColor(button, QIcon::Normal), button->palette().color(QPalette::Active, QPalette::ButtonText));
        }
        qApp->setStyleSheet("QPushButton { color: #12c456; }");
        const auto cleanup = qScopeGuard([] { qApp->setStyleSheet(QString()); });
        for (const QPushButton* button : {profile, source}) {
            QCOMPARE(markColor(button, QIcon::Normal), QColor("#12c456"));
            QVERIFY(markColor(button, QIcon::Disabled).alpha() < 128);  // (while the address is asked for)
        }
    }

    void trustedPageFollowsTheList()
    {
        FakeServer s;
        TrustedList& trusted = Plugin::instance().trusted();
        trusted.addClient("U1", "One");
        trusted.addClient("U2", "Two");
        TrustedPage page;
        page.load();
        auto* list = page.findChild<QTreeWidget*>("trustedClients");
        const auto uids = [list] {
            QStringList l;
            for (int i = 0; i < list->topLevelItemCount(); ++i)
                l << list->topLevelItem(i)->text(1);
            l.sort();
            return l;
        };
        QCOMPARE(uids(), (QStringList{"U1", "U2"}));
        list->topLevelItem(0)->setSelected(true);
        page.findChild<QPushButton*>("removeClient")->click();  // not applied yet
        QCOMPARE(uids(), QStringList{"U2"});
        trusted.addClient("U3", "Three");  // "Trust Sender", the picker's context menu…
        QCOMPARE(uids(), (QStringList{"U2", "U3"}));
        trusted.removeClient("U2");  // right click > Remove from Trusted List
        QCOMPARE(uids(), QStringList{"U3"});
        trusted.addClient("U1", "One");  // trusted again while its removal was pending: it stays
        QCOMPARE(uids(), (QStringList{"U1", "U3"}));
        page.apply();
        QVERIFY(trusted.containsClient("U1"));
        QVERIFY(trusted.containsClient("U3"));
        QVERIFY(!trusted.containsClient("U2"));
        // a removal that is applied
        list->clearSelection();
        for (int i = 0; i < list->topLevelItemCount(); ++i)
            list->topLevelItem(i)->setSelected(true);
        page.findChild<QPushButton*>("removeClient")->click();
        page.apply();
        QVERIFY(trusted.clients().isEmpty());
    }

    // ---- Add/Remove Server Group by ID
    void groupToggleShowsPlainNamesAndLabelsItsErrors()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "<b>Bold</b>", 10);
        GroupToggleModule m;
        QList<int> formats;
        FakeServer::onDialog("doa_group_id", [&](QWidget* w) {
            for (QLabel* l : w->findChildren<QLabel*>())
                if (l->text().contains("Bold"))
                    formats << l->textFormat();
            w->findChild<QLineEdit*>("id")->setText("9");
            click(w, "ok");
        });
        m.menuItems().first().handler(tab, 5);
        QCOMPARE(formats, QList<int>{Qt::PlainText});
        QCOMPARE(s.count("groupAdd"), 1);
        m.onServerError(FakeServer::answerOf(s.of("groupAdd").last(), ERROR_permissions_client_insufficient, "insufficient client permissions"));
        QVERIFY2(s.lastLine().contains("server group") && s.lastLine().contains("Bold") && s.lastLine().contains("insufficient client permissions"),
                 qPrintable(s.lastLine()));
    }

    void whatIsKeptAndLoggedStaysEnglish()
    {
        // the list of blocked messages is translated when it is shown; a log is read by whoever gets the report
        QTemporaryDir logs;
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        Logger::init(logs.path());
        setLanguage("ar");
        SpamConfig c;
        c.enabled = true;
        c.privateMsgs.blockAll = true;
        SpamBlockerModule::saveConfig(c);
        SpamBlockerModule spam;
        QVERIFY(spam.filterText(tab, TextMessageTarget_CLIENT, 5, "Guest", "uid-5", "hello"));
        QCOMPARE(SpamBlockerModule::recentlyBlocked().first().type, QString("private message"));
        QCOMPARE(SpamBlockerModule::recentlyBlocked().first().reason, QString("blocked"));
        SpamBlockerModule::clearRecentlyBlocked();
        GroupToggleModule m;
        FakeServer::onDialog("doa_group_id", [&](QWidget* w) {
            w->findChild<QLineEdit*>("id")->setText("9");
            click(w, "ok");
        });
        m.menuItems().first().handler(tab, 5);
        m.onServerError(FakeServer::answerOf(s.of("groupAdd").last(), ERROR_ok, "ok"));
        ActionSummary sum;
        sum.title = i18n("Poke All Clients");
        sum.ok = 2;
        QCOMPARE(sum.logLine(), i18n("Poke All Clients") + ": 2 succeeded, 0 failed, 0 skipped, 0 cancelled, 0 excluded");
        logInfo("test", sum.logLine());
        setLanguage("en");
        Logger::shutdown();
        const QString log = readLogs(logs.path());
        QVERIFY2(log.contains("Add server group 9, Guest: ok"), qPrintable(log));
        QCOMPARE(withoutDirectionMarks(log), log);
    }

    void aGroupNameWithAPlaceholderStaysWhole()
    {
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        Plugin::instance().state().onServerGroup(tab, 6, "%2 Admins", 1);
        QString shown;
        FakeServer::onDialog("doa_group_pick", [&](QWidget* w) {
            shown = w->findChild<QComboBox*>("group")->itemText(0);
            w->close();
        });
        for (const MenuItemSpec& i : mass::moveTopItems())
            if (i.text.startsWith("Move Server Group"))
                i.handler(tab, 0);
        QCOMPARE(shown, QString("%2 Admins (6)"));
    }

    // ---- a DOA dialog may be deleted while it runs (plugin shutdown): none of them lives on the stack
    void closingAllWindowsInsideADialogIsSafe_data()
    {
        QTest::addColumn<QString>("dialog");
        for (const char* name : {"doa_group_id", "doa_group_pick", "doa_blocked_message", "doa_confirm_typed", "doa_password", "doa_some_text", "doa_join_when_free", "doa_friend_add", "doa_ban_add", "doa_color", "doa_file", "doa_question"})
            QTest::newRow(name) << QString(name);
    }
    void closingAllWindowsInsideADialogIsSafe()
    {
        QFETCH(QString, dialog);
        FakeServer s;
        standardChannels(s);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(5, "Guest", 10);
        bool opened = false;
        FakeServer::onDialog(dialog, [&](QWidget*) {
            opened = true;
            closeDoaWindows();
        });
        if (dialog == "doa_group_id") {
            GroupToggleModule m;
            m.menuItems().first().handler(tab, 5);
        } else if (dialog == "doa_group_pick") {
            Plugin::instance().state().onServerGroup(tab, 6, "Admins", 1);
            for (const MenuItemSpec& i : mass::moveTopItems())
                if (i.text.startsWith("Move Server Group"))
                    i.handler(tab, 0);
        } else if (dialog == "doa_blocked_message") {
            SpamConfig c;
            c.enabled = true;
            c.noteInChat = false;
            c.privateMsgs.blockAll = true;
            SpamBlockerModule::saveConfig(c);
            SpamBlockerModule m;
            QVERIFY(m.filterText(tab, TextMessageTarget_CLIENT, 5, "Guest", "uid-5", "<img src=x>"));
            SpamBlockerPage page;
            page.load();
            auto* list = page.findChild<QTreeWidget*>("blocked");
            QCOMPARE(list->topLevelItemCount(), 1);
            QVERIFY(!list->topLevelItem(0)->toolTip(5).contains("<img"));  // (shown as text, not as a picture)
            page.findChild<QPushButton*>("showBlocked")->click();
            SpamBlockerModule::clearRecentlyBlocked();
        } else if (dialog == "doa_confirm_typed") {
            QVERIFY(!confirmTyped(nullptr, "Sure?"));
        } else if (dialog == "doa_password") {
            QVERIFY(!askPassword(nullptr, "Room"));
        } else if (dialog == "doa_join_when_free") {
            JoinWhenFreeModule m;
            for (const MenuItemSpec& i : m.menuItems())
                if (i.text.startsWith("Join When Free"))
                    i.handler(tab, 20);
            QTRY_VERIFY(opened);  // (the dialog opens after the menu's callback)
        } else if (dialog == "doa_friend_add") {
            auto* window = new QWidget;  // like the settings window: it goes with the dialog
            window->setObjectName("doa_settings");
            auto* page = new FriendsPage(window);
            page->load();
            page->findChild<QPushButton*>("add")->click();
        } else if (dialog == "doa_ban_add") {
            BanManagerWindow::open(tab);
            for (QWidget* w : QApplication::topLevelWidgets())
                if (w->objectName() == "doa_ban_manager")
                    w->findChild<QPushButton*>("add")->click();
            s.sent.clear();  // (the window asked for the ban list)
        } else if (dialog == "doa_color") {
            auto* window = new QWidget;
            window->setObjectName("doa_settings");
            auto* page = new ThemesPage(window);
            page->load();
            FakeServer::onDialog("doa_theme_name", [](QWidget* w) { w->findChild<QPushButton*>("ok")->click(); });
            page->findChild<QPushButton*>("duplicate")->click();
            FakeServer::onDialog(dialog, [&](QWidget*) {
                opened = true;
                closeDoaWindows();
            });
            auto* roles = page->findChild<QTreeWidget*>("roles");
            roles->setCurrentItem(roles->topLevelItem(0)->child(0));
            page->findChild<QPushButton*>("pick")->click();
        } else if (dialog == "doa_file") {
            auto* window = new QWidget;
            window->setObjectName("doa_settings");
            auto* page = new GeneralPage(window);
            page->load();
            page->findChild<QPushButton*>("backup")->click();
        } else if (dialog == "doa_question") {  // asked from a context menu
            HistoryEntry entry;
            entry.key = "S1|127.0.0.1|9987";
            entry.serverName = "Server";
            entry.typedHost = "127.0.0.1";
            entry.typedPort = 9987;
            entry.last = QDateTime::currentDateTime();
            ConnectionHistoryModule::change([&](HistoryStore& h) { h.recordConnect(entry); });
            ConnectionHistoryWindow::open();
            QPointer<QWidget> window = FakeServer::window("doa_connection_history");
            QVERIFY(window);
            auto* tree = window->findChild<QTreeWidget*>();
            QVERIFY(tree->topLevelItemCount() > 0);
            QTimer::singleShot(50, [] {
                for (QWidget* w : QApplication::topLevelWidgets())
                    if (auto* menu = qobject_cast<QMenu*>(w); menu && menu->objectName() == "historyMenu") {
                        menu->setActiveAction(menu->actions().last());
                        QTest::keyClick(menu, Qt::Key_Return);
                        return;  // the other windows of the list may be deleted by now
                    }
            });
            emit tree->customContextMenuRequested(tree->visualItemRect(tree->topLevelItem(0)).center());
            QTRY_VERIFY(opened);
            QVERIFY(!window);
            ConnectionHistoryModule::remove(entry.key);
        } else {
            QVERIFY(!askText(nullptr, dialog, "Name:", "x"));
        }
        QVERIFY(opened);
        QVERIFY(s.sent.isEmpty());
    }
};
DOA_TEST(ProtectionModuleTests)

#include "test_protection_modules.moc"
