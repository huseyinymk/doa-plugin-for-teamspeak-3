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

#include "core/general_settings.h"
#include "core/mic_control.h"
#include "fake_tabs.h"
#include "modules/notify/recording_alert.h"

#include <QTimer>
#include <QtTest>

using namespace doa;
using namespace faketabs;

namespace {
ClientMoveEvent move(anyID client, uint64 from, uint64 to)
{
    ClientMoveEvent ev;
    ev.sch = 1;
    ev.clientId = client;
    ev.oldChannel = from;
    ev.newChannel = to;
    ev.visibility = to ? RETAIN_VISIBILITY : LEAVE_VISIBILITY;
    return ev;
}

bool mic() { return g_tabs[1].selfInts.value(CLIENT_INPUT_MUTED) != 0; }

// one tab; Rec (client 5) records in my channel 10
struct Setup {
    Scene scene;
    FakeTab& tab;
    RecordingAlertModule module;
    explicit Setup(bool enabled = true, bool muteMic = true) : tab(scene.addTab(1))
    {
        micArbiter(1).releaseAll();  // the arbiters live as long as the process
        tab.clients.insert(5, {QStringLiteral("Rec"), QStringLiteral("R="), 10, true});
        RecordingConfig c = RecordingConfig::load();
        c.enabled = enabled;
        c.muteMic = muteMic;
        c.save();
    }
    ~Setup() { micArbiter(1).releaseAll(); }
    void disconnect()
    {
        tab.status = STATUS_DISCONNECTED;
        module.onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
    }
    void connect()
    {
        tab.status = STATUS_CONNECTION_ESTABLISHED;
        module.onConnectStatusChange(1, STATUS_CONNECTION_ESTABLISHED, 0);
    }
};
}  // namespace

// Recording Alert against a simulated TeamSpeak.
class RecordingModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void reloadRemembersRecordersSilently()
    {
        // the plugin is enabled (or reloaded) while somebody records: not announced again, the microphone rule applies
        Setup s;
        s.module.init();
        s.module.onClientUpdated(1, 5);  // e.g. they rename themselves right after
        runDelayed(s.module);
        QVERIFY2(!printed(QStringLiteral("is recording")), qPrintable(g_printed.join('|')));
        QVERIFY(mic());
        // what starts later is announced
        s.tab.clients.insert(6, {QStringLiteral("New"), QStringLiteral("N="), 10, true});
        s.module.onClientUpdated(1, 6);
        QVERIFY(printed(QStringLiteral("New is recording")));
    }

    void myOtherTabIsNoStranger()
    {
        // I record in my second tab, in the same channel
        Setup s;
        s.tab.clients.remove(5);
        s.module.init();
        FakeTab& second = s.scene.addTab(2);
        second.me = 9;
        second.clients.insert(9, {QStringLiteral("Me too"), QStringLiteral("M="), 10, true});
        s.tab.clients.insert(9, {QStringLiteral("Me too"), QStringLiteral("M="), 10, true});
        s.module.onClientUpdated(1, 9);
        QVERIFY2(!printed(QStringLiteral("is recording")), qPrintable(g_printed.join('|')));
        QVERIFY(!mic());
    }

    void twoTabsAlertOnce()
    {
        Setup s;
        s.tab.clients.remove(5);
        RecordingConfig c = RecordingConfig::load();
        c.sound = true;
        c.tray = false;
        c.save();
        FakeTab& second = s.scene.addTab(2);
        second.me = 9;
        second.clients.insert(9, {QStringLiteral("Me too"), QStringLiteral("M="), 10});
        s.tab.clients.insert(9, {QStringLiteral("Me too"), QStringLiteral("M="), 10});
        s.module.init();
        static QList<uint64> sounds;
        sounds.clear();
        TS3Functions f = ts3();
        f.getResourcesPath = [](char* out, size_t max) { strncpy_s(out, max, "C:/", _TRUNCATE); };
        f.playWaveFile = [](uint64 sch, const char*) -> unsigned { sounds << sch; return ERROR_ok; };
        Plugin::instance().setFunctions(f);
        for (uint64 sch : {2, 1}) {
            g_tabs[sch].clients.insert(5, {QStringLiteral("Rec"), QStringLiteral("R="), 10, true});
        }
        s.module.onClientUpdated(2, 5);
        s.module.onClientUpdated(1, 5);
        QCOMPARE(sounds, QList<uint64>{1});
        QCOMPARE(g_printed.filter(QStringLiteral("is recording")).size(), 2);  // each tab has its own chat
        // a recorder only the other tab sees: that one alerts
        sounds.clear();
        g_tabs[2].clients.insert(6, {QStringLiteral("Rec2"), QStringLiteral("R2="), 10, true});
        s.module.onClientUpdated(2, 6);
        QCOMPARE(sounds, QList<uint64>{2});
    }

    void newConnectionAnnouncesRecorders()
    {
        Setup s;
        s.tab.status = STATUS_DISCONNECTED;
        s.module.init();
        s.connect();
        runDelayed(s.module);
        QVERIFY(printed(QStringLiteral("Rec is recording")));
        QVERIFY(mic());
    }

    void fewerRecordersDoNotMuteAgain()
    {
        Setup s;
        s.tab.clients.insert(6, {QStringLiteral("Two"), QStringLiteral("T="), 10, true});
        s.tab.clients.insert(7, {QStringLiteral("Three"), QStringLiteral("H="), 20, true});
        s.module.init();
        runDelayed(s.module);
        QVERIFY(mic());
        s.tab.selfInts[CLIENT_INPUT_MUTED] = 0;  // unmuted by hand
        s.tab.clients[6].recording = false;      // one of the two stops
        s.module.onClientUpdated(1, 6);
        QVERIFY(!mic());
        // another channel with a recorder of its own: that is another recorder
        s.tab.clients[1].channel = 20;
        s.module.onClientMove(move(1, 10, 20));
        QVERIFY(mic());
    }

    void muteSurvivesAReconnectAndIsGivenBack()
    {
        Setup s;
        s.module.init();
        runDelayed(s.module);
        QVERIFY(mic());
        s.disconnect();
        s.tab.clients.remove(5);  // the recorder left meanwhile; the tab is still muted
        s.connect();
        runDelayed(s.module);
        QVERIFY(!mic());
    }

    void lostMuteIsMadeAgainAfterAReconnect()
    {
        Setup s;
        s.module.init();
        runDelayed(s.module);
        micArbiter(1).acquire(QStringLiteral("away"));  // Away holds it too
        s.disconnect();
        s.tab.selfInts[CLIENT_INPUT_MUTED] = 0;  // the new connection starts with a live microphone
        s.connect();
        s.module.onClientMove(move(5, 20, 10));  // an event before Away put its mute back: not a manual unmute
        QVERIFY(micArbiter(1).holds(QStringLiteral("away")));
        micArbiter(1).reapply();  // what Away does 2 s after a reconnect
        runDelayed(s.module);
        QVERIFY(mic());
        QVERIFY(micArbiter(1).holds(QStringLiteral("recording")));
    }

    void microphoneMutedByHandStaysMuted()
    {
        // DOA muted it (Away, or a recorder), I unmuted it and muted it again: my own mute now, whoever lets go later
        Setup s;
        s.module.init();
        runDelayed(s.module);
        QVERIFY(mic());
        for (const int muted : {0, 1}) {
            s.tab.selfInts[CLIENT_INPUT_MUTED] = muted;
            s.module.onClientUpdated(1, s.tab.me);
        }
        s.tab.clients[5].recording = false;
        s.module.onClientUpdated(1, 5);
        QVERIFY(mic());
    }

    void microphoneUnmutedByHandStaysOnOverAReconnect()
    {
        // away with the microphone muted, I unmute it to talk; after a reconnect Away does not mute it again
        Setup s(false, false);
        s.module.init();
        runDelayed(s.module);
        micArbiter(1).acquire(QStringLiteral("away"));
        QVERIFY(mic());
        s.tab.selfInts[CLIENT_INPUT_MUTED] = 0;
        s.module.onClientUpdated(1, s.tab.me);
        s.disconnect();
        s.connect();
        micArbiter(1).reapply();  // what Away does 2 s after a reconnect
        runDelayed(s.module);
        QVERIFY(!mic());
    }

    void updatesOfMineAfterAReconnectAreNoManualUnmute()
    {
        Setup s(false, false);
        s.module.init();
        runDelayed(s.module);
        micArbiter(1).acquire(QStringLiteral("away"));
        s.disconnect();
        s.tab.selfInts[CLIENT_INPUT_MUTED] = 0;  // the new connection starts with a live microphone
        s.connect();
        s.module.onClientUpdated(1, s.tab.me);  // TeamSpeak's own update right after connecting
        micArbiter(1).reapply();
        QVERIFY(mic());
        runDelayed(s.module);
        micArbiter(1).release(QStringLiteral("away"));
        QVERIFY(!mic());
    }

    void muteWorksWithoutAnnouncements()
    {
        Setup s(false, true);
        s.module.init();
        runDelayed(s.module);
        QVERIFY(mic());
        s.tab.clients.insert(6, {QStringLiteral("New"), QStringLiteral("N="), 10, true});
        s.module.onClientUpdated(1, 6);
        QVERIFY2(!printed(QStringLiteral("is recording")), qPrintable(g_printed.join('|')));
        s.tab.clients.remove(5);
        s.module.onClientMove(move(5, 10, 0));
        s.tab.clients.remove(6);
        s.module.onClientMove(move(6, 10, 0));
        QVERIFY(!mic());
    }

    void myOwnMoveReadsNoFullRecords()
    {
        Setup s(true, false);
        s.tab.clients.remove(5);
        for (anyID id = 20; id < 40; ++id)
            s.tab.clients.insert(id, {QStringLiteral("C"), QStringLiteral("C="), 20});
        s.module.init();
        runDelayed(s.module);
        g_clientReads = 0;
        s.tab.clients[1].channel = 20;
        s.module.onClientMove(move(1, 10, 20));
        QCOMPARE(g_clientReads, 0);
    }

    void microphoneIsOnAgainForTheRightReason()
    {
        Setup s;
        s.module.init();
        runDelayed(s.module);
        QVERIFY(mic());
        RecordingConfig c = RecordingConfig::load();
        c.muteMic = false;
        c.save();
        QVERIFY(!mic());
        QVERIFY2(!printed(QStringLiteral("nobody in your channel")), qPrintable(g_printed.join('|')));  // Rec still does
        QVERIFY(printed(QStringLiteral("Your microphone is on again")));
        c.muteMic = c.exemptTrusted = true;
        c.save();
        QVERIFY(mic());
        g_printed.clear();
        Plugin::instance().trusted().addClient(QStringLiteral("R="), QStringLiteral("Rec"));  // trusted from now on
        QVERIFY(!mic());
        QVERIFY2(!printed(QStringLiteral("nobody in your channel")), qPrintable(g_printed.join('|')));
        s.tab.clients.insert(6, {QStringLiteral("New"), QStringLiteral("N="), 10, true});
        s.module.onClientUpdated(1, 6);
        QVERIFY(mic());
        s.tab.clients.remove(5);
        s.module.onClientMove(move(5, 10, 0));
        s.tab.clients[6].recording = false;
        s.module.onClientUpdated(1, 6);
        QVERIFY(printed(QStringLiteral("nobody in your channel records any more")));
    }

    void whoStoppedOutOfViewIsNotAnnounced()
    {
        Setup s;
        s.tab.clients[5].channel = 20;
        s.tab.channels.insert(30, {QStringLiteral("Unseen")});
        s.tab.channels[30].subscribed = false;
        s.module.init();
        s.module.onClientUpdated(1, 5);
        ClientMoveEvent out = move(5, 20, 30);
        out.visibility = LEAVE_VISIBILITY;
        s.module.onClientMove(out);  // (their data can still be read in this event)
        s.tab.clients[5].recording = false;
        s.tab.clients[5].channel = 10;
        s.module.onClientMove(move(5, 30, 10));
        QVERIFY2(!printed(QStringLiteral("is recording")), qPrintable(g_printed.join('|')));
    }

    void scanOfAnEarlierConnectionIsDropped()
    {
        // the tab connects, drops and connects again within the 3 s before the scan
        Setup s;
        s.tab.clients.remove(5);
        s.module.init();
        runDelayed(s.module);
        micArbiter(1).acquire(QStringLiteral("away"));
        s.disconnect();
        s.tab.selfInts[CLIENT_INPUT_MUTED] = 0;  // the new connection starts with a live microphone
        s.connect();
        s.disconnect();
        s.connect();
        const QList<QTimer*> scans = s.module.findChildren<QTimer*>();
        QCOMPARE(scans.size(), 2);
        scans.first()->start(0);
        QTest::qWait(20);
        QVERIFY(micArbiter(1).holds(QStringLiteral("away")));  // no manual unmute
    }

    void aTrustedGroupGivesTheMicrophoneBack()
    {
        Setup s(true, false);
        RecordingConfig c = RecordingConfig::load();
        c.muteMic = c.exemptTrusted = true;
        c.save();
        Plugin::instance().trusted().setServerGroups(QStringLiteral("S1"), {77});
        s.module.init();
        s.connect();
        runDelayed(s.module);
        QVERIFY(micArbiter(1).holds(QStringLiteral("recording")));
        s.tab.clients[5].serverGroups = QStringLiteral("77");
        s.module.onClientUpdated(1, 5);
        QVERIFY(!micArbiter(1).holds(QStringLiteral("recording")));
        s.tab.clients[5].serverGroups = QStringLiteral("8");
        s.module.onClientUpdated(1, 5);
        QVERIFY(micArbiter(1).holds(QStringLiteral("recording")));
    }

    void noticesToRecordersArePaced()
    {
        Setup s(true, false);
        GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
        g.floodProtection = true;
        g.floodIntervalMs = 1000;
        g.save(Plugin::instance().settings());
        RecordingConfig c = RecordingConfig::load();
        c.notifyRecorder.enabled = true;
        c.save();
        s.tab.clients.insert(6, {QStringLiteral("Two"), QStringLiteral("T="), 10, true});
        s.tab.clients.insert(7, {QStringLiteral("Three"), QStringLiteral("H="), 10, true});
        s.tab.status = STATUS_DISCONNECTED;
        s.module.init();
        s.connect();
        runDelayed(s.module);
        QCOMPARE(g_sent.size(), 1);
        QCOMPARE(g_sent.first().second, QStringLiteral("Please do not record me, Rec."));
        QTRY_COMPARE(g_sent.size(), 3);
    }
};
DOA_TEST(RecordingModuleTests)
#include "test_recording_module.moc"
