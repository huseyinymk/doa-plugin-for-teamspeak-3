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

#include "core/mic_control.h"
#include "fake_tabs.h"
#include "modules/away/away_module.h"
#include "ui/away_page.h"

#include <QComboBox>
#include <QTimer>
#include <QtTest>

using namespace doa;
using namespace faketabs;

namespace {
int self(uint64 sch, size_t flag) { return g_tabs[sch].selfInts.value(flag); }

struct Setup {
    Scene scene;
    AwayModule module;
    AwayConfig away;
    AutoReplyConfig reply;
    Setup()
    {
        for (uint64 sch : {1, 2})
            micArbiter(sch).releaseAll();  // the arbiters live as long as the process
        away.message = QStringLiteral("gone");
        away.muteSpeakers = true;
        reply.enabled = true;
        reply.awayText = QStringLiteral("away");
    }
    ~Setup()
    {
        for (uint64 sch : {1, 2})
            micArbiter(sch).releaseAll();
    }
    void start()
    {
        AwayModule::save(away, reply);
        module.init();
    }
    void toggle() { module.onHotkey(QStringLiteral("doa_away_toggle")); }
    void disconnect(uint64 sch)
    {
        g_tabs[sch].status = STATUS_DISCONNECTED;
        Plugin::instance().state().onConnectStatus(sch, STATUS_CONNECTING);  // the cached server goes
        module.onConnectStatusChange(sch, STATUS_DISCONNECTED, 0);
    }
    void connect(uint64 sch)
    {
        g_tabs[sch].status = STATUS_CONNECTION_ESTABLISHED;
        module.onConnectStatusChange(sch, STATUS_CONNECTION_ESTABLISHED, 0);
    }
    // a private message from a stranger; the answer (sent from the event loop), or nothing
    QString answerOn(uint64 sch, const QString& uid)
    {
        g_sent.clear();
        ChatMessage m;
        m.kind = ChatMessage::Private;
        m.sch = sch;
        m.from = 9;
        m.fromName = QStringLiteral("Someone");
        m.fromUid = uid;
        m.text = QStringLiteral("hi");
        module.onChatMessage(m);
        QTest::qWait(20);
        return g_sent.isEmpty() ? QString() : g_sent.last().second;
    }
};
const QString kUid1 = QStringLiteral("AAAAAAAAAAAAAAAAAAAAAAAAAAA=");
const QString kUid2 = QStringLiteral("BBBBBBBBBBBBBBBBBBBBBBBBBBA=");
}  // namespace

// Away and Auto Reply against a simulated TeamSpeak.
class AwayModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void autoReplyFollowsTheTab()
    {
        // Away is limited to server S1: on S2 I look online, so nobody there is told that I am away
        Setup s;
        s.scene.addTab(1, QStringLiteral("S1"));
        s.scene.addTab(2, QStringLiteral("S2"));
        s.away.scope.all = false;
        s.away.scope.servers = QStringList{QStringLiteral("S1")};
        s.start();
        s.toggle();
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_ZZZ));
        QCOMPARE(self(2, CLIENT_AWAY), int(AWAY_NONE));
        QCOMPARE(s.answerOn(2, kUid1), QString());
        QCOMPARE(s.answerOn(1, kUid1), QStringLiteral("away"));
        // away switched off in TeamSpeak's own menu: not away there any more
        g_tabs[1].selfInts[CLIENT_AWAY] = AWAY_NONE;
        QCOMPARE(s.answerOn(1, kUid2), QString());
    }

    void reconnectLeavesMyOwnAwayMessageAlone()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        QCOMPARE(tab.awayMessage, QStringLiteral("gone"));
        tab.awayMessage = QStringLiteral("At dinner");  // written in TeamSpeak
        s.module.onClientUpdated(1, tab.me);
        s.disconnect(1);
        tab.selfInts[CLIENT_AWAY] = AWAY_NONE;  // the new connection lost the away status
        tab.awayMessage.clear();
        s.connect(1);
        s.module.onClientUpdated(1, tab.me);  // TeamSpeak's update before DOA looked
        runDelayed(s.module);
        QCOMPARE(tab.awayMessage, QString());
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_NONE));
    }

    void reconnectPutsDoasAwayBack()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        s.module.onClientUpdated(1, tab.me);
        s.disconnect(1);
        tab.selfInts[CLIENT_AWAY] = AWAY_NONE;
        tab.awayMessage.clear();
        s.connect(1);
        s.module.onClientUpdated(1, tab.me);
        runDelayed(s.module);
        QCOMPARE(tab.awayMessage, QStringLiteral("gone"));
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_ZZZ));
    }

    void otherServerOnTheTabKeepsDoasMutesDoas()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1, QStringLiteral("S1"));
        s.start();
        s.toggle();
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 1);
        // the tab connects to another server; TeamSpeak keeps its mutes (and the away status)
        s.disconnect(1);
        tab.server = QStringLiteral("S2");
        s.connect(1);
        runDelayed(s.module);
        s.toggle();  // Back
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_INPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_NONE));
    }

    void otherServerOutOfScopeIsGivenBackAtOnce()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1, QStringLiteral("S1"));
        s.away.scope.all = false;
        s.away.scope.servers = QStringList{QStringLiteral("S1")};
        s.start();
        s.toggle();
        s.disconnect(1);
        tab.server = QStringLiteral("S2");
        s.connect(1);
        runDelayed(s.module);
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_INPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_NONE));
    }

    void backWhileDisconnectedIsUndoneAfterTheReconnect()
    {
        Setup s;
        s.scene.addTab(1);
        s.start();
        s.toggle();
        s.disconnect(1);
        s.toggle();  // Back, while the tab has no connection
        s.connect(1);
        runDelayed(s.module);
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_INPUT_MUTED), 0);
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_NONE));
    }

    void speakersMutedByHandMeanwhileStayMuted()
    {
        // DOA muted them, the user unmuted them while away and muted them again: their own mute now
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 1);
        s.module.onClientUpdated(1, tab.me);  // TeamSpeak reports DOA's changes
        for (const int muted : {0, 1}) {
            tab.selfInts[CLIENT_OUTPUT_MUTED] = muted;
            s.module.onClientUpdated(1, tab.me);
        }
        s.toggle();  // Back
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 1);
    }

    void aLateMuteIsNoManualUnmute()
    {
        // an update of mine (another variable) arrives while TeamSpeak does not show DOA's mute yet: still DOA's to undo
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        tab.selfInts[CLIENT_OUTPUT_MUTED] = 0;
        s.module.onClientUpdated(1, tab.me);
        tab.selfInts[CLIENT_OUTPUT_MUTED] = 1;
        s.module.onClientUpdated(1, tab.me);
        s.toggle();  // Back
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
    }

    void reconnectMutesTheSpeakersAgain()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        s.module.onClientUpdated(1, tab.me);
        s.disconnect(1);
        tab.selfInts[CLIENT_OUTPUT_MUTED] = 0;  // the new connection starts with the speakers on
        s.connect(1);
        s.module.onClientUpdated(1, tab.me);  // TeamSpeak's update before DOA looked: not the user's doing
        runDelayed(s.module);
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 1);
        s.toggle();
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
        // unmuted by hand before the connection was lost: stays so
        s.toggle();
        s.module.onClientUpdated(1, tab.me);
        tab.selfInts[CLIENT_OUTPUT_MUTED] = 0;
        s.module.onClientUpdated(1, tab.me);
        s.disconnect(1);
        s.connect(1);
        runDelayed(s.module);
        QCOMPARE(self(1, CLIENT_OUTPUT_MUTED), 0);
    }

    void refusedMoveNamesTheReason()
    {
        Setup s;
        s.scene.addTab(1);
        AwayModule::setAfkChannel(QStringLiteral("S1"), 20);
        s.away.moveToAfk = true;
        s.start();
        g_moveError = ERROR_client_invalid_id;
        s.toggle();
        QVERIFY2(printed(QStringLiteral("could not move you to the AFK channel (")), qPrintable(g_printed.join('|')));
    }

    void afkChannelFollowsARecreatedChannel()
    {
        Setup s;
        s.scene.addTab(1);
        AwayModule::setAfkChannel(QStringLiteral("S1"), 20);
        QVERIFY(!AwayModule::remapAfkChannel(QStringLiteral("S1"), {{10, 60}}));
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(20));
        QVERIFY(AwayModule::remapAfkChannel(QStringLiteral("S1"), {{10, 60}, {20, 61}}));
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(61));
        QVERIFY(!AwayModule::remapAfkChannel(QStringLiteral("S2"), {{10, 60}, {20, 61}}));  // no AFK channel there
    }

    void pageKeepsAnAfkChannelItDidNotChange()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        AwayModule::setAfkChannel(QStringLiteral("S1"), 20);
        s.start();
        AwayPage page;
        page.load();
        // the AFK channel was deleted and recreated while the page was open: OK does not write the old id back
        QVERIFY(AwayModule::remapAfkChannel(QStringLiteral("S1"), {{20, 61}}));
        page.apply();
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(61));
        // it does not exist at the moment (the page shows "(none)"): still remembered, so a recreated one can follow
        page.load();
        page.apply();
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(61));
        // a choice made on the page is stored
        auto* box = page.findChild<QComboBox*>(QStringLiteral("afkChannel"));
        box->setCurrentIndex(box->findData(static_cast<qulonglong>(10)));
        page.apply();
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(10));
        box->setCurrentIndex(0);  // (none)
        page.apply();
        QCOMPARE(AwayModule::afkChannel(QStringLiteral("S1")), uint64(0));
        Q_UNUSED(tab);
    }

    void talkingWhileMutedIsNoActivity()
    {
        // away and muted, somebody else talks in the room: TeamSpeak reports my microphone (muted) as talking
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.away.autoAway = true;
        s.away.muteMic = true;
        qApp->setProperty("doa_idle_override_secs", 100000);
        s.start();
        const auto poll = [&] {
            for (QTimer* t : s.module.findChildren<QTimer*>())
                if (t->isActive() && !t->isSingleShot())
                    QMetaObject::invokeMethod(t, "timeout", Qt::DirectConnection);
        };
        poll();
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_ZZZ));
        QCOMPARE(self(1, CLIENT_INPUT_MUTED), 1);
        for (int status : {STATUS_NOT_TALKING, STATUS_TALKING_WHILE_DISABLED, STATUS_NOT_TALKING}) {
            s.module.onTalkStatusChange(1, status, false, tab.me);
            poll();
            QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_ZZZ));
            QCOMPARE(self(1, CLIENT_INPUT_MUTED), 1);
        }
        s.module.onTalkStatusChange(1, STATUS_TALKING, false, tab.me);  // heard: I am back
        poll();
        QCOMPARE(self(1, CLIENT_AWAY), int(AWAY_NONE));
        qApp->setProperty("doa_idle_override_secs", QVariant());
    }

    void awayIsSaidOnlyWhereItHappens()
    {
        // Away is limited to S1, I am only on S2: nobody sees me away, and the microphone stays open
        Setup s;
        s.scene.addTab(1, QStringLiteral("S2"));
        s.away.scope.all = false;
        s.away.scope.servers = QStringList{QStringLiteral("S1")};
        s.away.autoAway = true;
        s.start();
        const auto idle = [&](int seconds) {
            qApp->setProperty("doa_idle_override_secs", seconds);
            for (QTimer* t : s.module.findChildren<QTimer*>())
                if (t->isActive() && !t->isSingleShot())
                    t->start(0);
            QTest::qWait(20);
        };
        idle(36000);
        idle(0);
        qApp->setProperty("doa_idle_override_secs", QVariant());
        QVERIFY2(g_printed.isEmpty(), qPrintable(g_printed.join('|')));
        s.toggle();
        QVERIFY(!printed(QStringLiteral("You are away now")));
        QVERIFY(printed(QStringLiteral("Away does nothing here")));
        s.toggle();
        QVERIFY(!printed(QStringLiteral("Welcome back")));
        s.scene.addTab(2, QStringLiteral("S1"));
        s.toggle();
        QVERIFY(printed(QStringLiteral("You are away now")));
        g_printed.clear();
        s.toggle();
        QVERIFY(printed(QStringLiteral("Welcome back: away is off.")));
    }

    void backWithMyOwnAwayMessageSaysOneThing()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        s.start();
        s.toggle();
        tab.awayMessage = QStringLiteral("At dinner");  // written in TeamSpeak
        s.module.onClientUpdated(1, tab.me);
        s.toggle();
        QVERIFY(printed(QStringLiteral("you are still away in TeamSpeak")));
        QVERIFY(!printed(QStringLiteral("away is off")));
    }

    void backIsSaidWhereIAmBack()
    {
        Setup s;
        FakeTab& own = s.scene.addTab(1);
        s.scene.addTab(2);
        s.start();
        s.toggle();
        own.awayMessage = QStringLiteral("At dinner");
        s.module.onClientUpdated(1, own.me);
        s.toggle();
        QVERIFY(printed(QStringLiteral("you are still away in TeamSpeak")));
        QVERIFY(printed(QStringLiteral("Welcome back: away is off.")));  // on the other tab
    }

    void backWhileAwaySinceBeforeSaysSo()
    {
        Setup s;
        FakeTab& tab = s.scene.addTab(1);
        tab.selfInts[CLIENT_AWAY] = AWAY_ZZZ;  // set in TeamSpeak, before Set Away
        s.start();
        s.toggle();
        s.toggle();
        QCOMPARE(tab.selfInts[CLIENT_AWAY], int(AWAY_ZZZ));
        QVERIFY(printed(QStringLiteral("you are still away in TeamSpeak")));
        QVERIFY(!printed(QStringLiteral("away is off")));
    }

    void backFromAnAfkChannelThatIsNoneAnyMore()
    {
        for (uint64 now : {30, 0}) {
            Setup s;
            FakeTab& tab = s.scene.addTab(1);
            tab.channels.insert(30, {QStringLiteral("AFK 2")});
            s.away.moveToAfk = true;
            s.start();
            AwayModule::setAfkChannel(QStringLiteral("S1"), 20);
            s.toggle();
            QCOMPARE(g_moves, QList<uint64>{20});
            tab.clients[1].channel = 20;
            AwayModule::setAfkChannel(QStringLiteral("S1"), now);
            s.toggle();
            QCOMPARE(g_moves, (QList<uint64>{20, 10}));
        }
    }

    void pollRunsOnlyWhenNeeded()
    {
        // "Set Away" by hand without {duration} and without automatic away: nothing to look at every 5 seconds
        Setup s;
        s.scene.addTab(1);
        s.start();
        const auto polling = [&] {
            for (QTimer* t : s.module.findChildren<QTimer*>())
                if (t->isActive() && !t->isSingleShot())
                    return true;
            return false;
        };
        QVERIFY(!polling());
        s.toggle();
        QVERIFY(!polling());
        s.toggle();
        s.away.message = QStringLiteral("{duration}");
        AwayModule::save(s.away, s.reply);
        QVERIFY(!polling());
        s.toggle();
        QVERIFY(polling());
        s.toggle();
        QVERIFY(!polling());
        s.away.autoAway = true;
        s.away.message = QStringLiteral("gone");
        AwayModule::save(s.away, s.reply);
        QVERIFY(polling());
    }
};
DOA_TEST(AwayModuleTests)
#include "test_away_module.moc"
