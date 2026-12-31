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

#include "fake_tabs.h"
#include "core/hub.h"
#include "modules/channels/join_when_free.h"
#include "modules/mass_actions/common.h"
#include "modules/mass_actions/messaging.h"

#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QtTest>
#include <functional>

using namespace doa;
using namespace faketabs;

namespace {
QDialog* dialog(const char* name)
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String(name) && w->isVisible())
            return qobject_cast<QDialog*>(w);
    return nullptr;
}

// Me in 10; the target 20 (not subscribed) with the sub-channels 21 and 22 (21 is subscribed already), and 30 elsewhere.
struct Setup {
    Scene scene;
    FakeTab& tab;
    JoinWhenFreeModule module;
    Setup() : tab(scene.addTab(1))
    {
        tab.channels[20].subscribed = false;
        tab.channels.insert(21, {QStringLiteral("Sub A"), 20, true});
        tab.channels.insert(22, {QStringLiteral("Sub B"), 20, false});
        tab.channels.insert(30, {QStringLiteral("Elsewhere"), 0, false});
        module.init();
    }
    ~Setup() { module.shutdown(); }
    // channel menu > Join When Free… > Start Waiting (`meanwhile` happens while the dialog is open)
    void wait(uint64 channel, const std::function<void()>& meanwhile = {})
    {
        Qt::TextFormat format = Qt::AutoText;
        QTimer clicker;
        QObject::connect(&clicker, &QTimer::timeout, [&] {
            if (QDialog* d = dialog("doa_join_when_free")) {
                if (meanwhile)
                    meanwhile();
                for (QLabel* l : d->findChildren<QLabel*>())
                    if (l->text().contains(QLatin1String("DOA Plugin waits until")))
                        format = l->textFormat();
                d->findChild<QPushButton*>(QStringLiteral("ok"))->click();
            }
        });
        clicker.start(5);
        module.menuItems().at(0).handler(1, channel);
        QTest::qWait(60);
        QCOMPARE(format, Qt::PlainText);  // a channel name like "<b>x" is no markup
    }
    void cancel() { module.menuItems().at(1).handler(1, 0); }
    void moveMe(uint64 channel)
    {
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 1;
        ev.oldChannel = tab.clients[1].channel;
        ev.newChannel = tab.clients[1].channel = channel;
        module.onClientMove(ev);
    }
    QList<uint64> sorted(QList<uint64> ids)
    {
        std::sort(ids.begin(), ids.end());
        return ids;
    }
};
}  // namespace

// Join When Free against a simulated TeamSpeak.
class JoinModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void familyLimitCountsUnsubscribedSubChannels()
    {
        Setup s;
        s.tab.channels[20].maxFamily = 2;
        s.tab.clients.insert(5, {QStringLiteral("A"), QStringLiteral("A="), 22});
        s.tab.clients.insert(6, {QStringLiteral("B"), QStringLiteral("B="), 22});
        s.wait(20);
        QCOMPARE(s.sorted(g_subscribed), (QList<uint64>{20, 22}));  // 21 was subscribed already
        QVERIFY(g_moves.isEmpty());  // two of two places are taken: no try the server would refuse
        // one of them leaves (they are visible now): joined at once
        s.tab.clients.remove(5);
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 5;
        ev.oldChannel = 22;
        ev.visibility = LEAVE_VISIBILITY;
        s.module.onClientMove(ev);
        QCOMPARE(g_moves, QList<uint64>{20});
        // joined: the sub-channel's subscription goes back (I am in the target itself)
        s.tab.clients[1].channel = 20;
        ev = ClientMoveEvent();
        ev.sch = 1;
        ev.clientId = 1;
        ev.oldChannel = 10;
        ev.newChannel = 20;
        s.module.onClientMove(ev);
        QVERIFY(printed(QStringLiteral("Joined Room")));
        QCOMPARE(g_unsubscribed, QList<uint64>{22});
    }

    void notWhileMessageAllChannelsMovesMe()
    {
        // it would take me out of the channel again a moment after I joined it, and the wait would be over
        Setup s;
        s.tab.channels[20].maxClients = 1;
        s.tab.clients.insert(5, {QStringLiteral("A"), QStringLiteral("A="), 20});
        s.wait(20);
        QVERIFY(g_moves.isEmpty());
        for (const MenuItemSpec& i : mass::messagingTopItems())
            if (i.text.startsWith(QLatin1String("Message All Channels")))
                i.handler(1, 0);
        QWidget* w = nullptr;
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_channels_message"))
                w = t;
        QVERIFY(w);
        w->findChild<QPlainTextEdit*>(QStringLiteral("message"))->setPlainText(QStringLiteral("hello"));
        s.tab.clients.insert(6, {QStringLiteral("B"), QStringLiteral("B="), 10});  // (my channel is not lost)
        w->findChild<QPushButton*>(QStringLiteral("run"))->click();
        QCOMPARE(g_moves, QList<uint64>{20});  // its first channel
        s.moveMe(20);
        QVERIFY(!printed(QStringLiteral("Joined Room")));
        s.moveMe(10);
        s.tab.clients.remove(5);
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 5;
        ev.oldChannel = 20;
        ev.visibility = LEAVE_VISIBILITY;
        s.module.onClientMove(ev);  // room now, but not for me at the moment
        QCOMPARE(g_moves, QList<uint64>{20});
        emit Hub::instance().cancelRequested();
        emit Hub::instance().serverError({1, ERROR_channel_maxclients_reached, QStringLiteral("full"), g_moveRc, {}, 0});
        QTRY_VERIFY(!mass::massActionBusy());
        s.module.onChannelEdited(1, 20);  // (or the 5 s tick)
        QCOMPARE(g_moves, (QList<uint64>{20, 20}));
    }

    void arrivedDuringMessageAllChannels()
    {
        // its last channel is the one I wait for, and the way home is refused: I am in it, the wait is over
        Setup s;
        s.tab.channels[20].maxClients = 1;
        s.tab.clients.insert(5, {QStringLiteral("A"), QStringLiteral("A="), 20});
        s.wait(20);
        s.tab.clients.remove(5);
        s.tab.clients[1].channel = 20;
        s.module.onChannelEdited(1, 20);  // (or the 5 s tick)
        QVERIFY(g_moves.isEmpty());
        QVERIFY(printed(QStringLiteral("Joined Room")));
        s.module.onChannelEdited(1, 20);
        QVERIFY(g_moves.isEmpty());
    }

    void floodErrorOnlyDelaysTheNextTry()
    {
        // a place became free while I was sending a lot: the server refuses this one try
        Setup s;
        s.wait(20);
        QCOMPARE(g_moves, QList<uint64>{20});
        s.module.onServerError({1, ERROR_client_is_flooding, QStringLiteral("client is flooding"), g_moveRc, {}, 0});
        QVERIFY2(!printed(QStringLiteral("ended")), qPrintable(g_printed.join('|')));
        s.cancel();  // it was still waiting
        QVERIFY2(printed(QStringLiteral("was cancelled")), qPrintable(g_printed.join('|')));
    }

    void subscriptionsGoBackWhenTheWaitEnds()
    {
        Setup s;
        s.tab.channels[20].maxFamily = 0;
        s.wait(20);
        QCOMPARE(s.sorted(g_subscribed), (QList<uint64>{20, 22}));
        s.cancel();
        QCOMPARE(s.sorted(g_unsubscribed), (QList<uint64>{20, 22}));
        // without a family limit only the channel itself is watched
        g_subscribed.clear();
        s.tab.channels[20].maxFamily = -1;
        s.tab.channels[20].maxClients = 0;
        s.wait(20);
        QCOMPARE(g_subscribed, QList<uint64>{20});
    }

    void subscriptionsGoBackWhenThePluginStops()
    {
        Setup s;
        s.tab.channels[20].maxClients = 0;
        s.wait(20);
        QCOMPARE(g_subscribed, QList<uint64>{20});
        s.module.shutdown();
        QCOMPARE(g_unsubscribed, QList<uint64>{20});
    }

    void subscribedToEverythingMeanwhileStays()
    {
        // the user chose "subscribe to all channels" while DOA waited: the channel is theirs now
        Setup s;
        s.tab.channels[20].maxClients = 0;
        s.wait(20);
        for (FakeChannel& c : s.tab.channels)
            c.subscribed = true;
        s.cancel();
        QVERIFY(g_unsubscribed.isEmpty());
    }

    void joinedChannelIsUnsubscribedWhenILeaveIt()
    {
        // TeamSpeak keeps the channel I am in subscribed: DOA's own subscription to it goes back when I leave
        Setup s;
        s.wait(20);
        QCOMPARE(g_subscribed, QList<uint64>{20});
        QCOMPARE(g_moves, QList<uint64>{20});
        s.moveMe(20);
        QVERIFY(printed(QStringLiteral("Joined Room")));
        QVERIFY(g_unsubscribed.isEmpty());
        s.moveMe(10);
        QCOMPARE(g_unsubscribed, QList<uint64>{20});
        s.moveMe(20);
        s.moveMe(10);
        QCOMPARE(g_unsubscribed, QList<uint64>{20});  // once
        // subscribed to all channels while I was in it: theirs
        g_unsubscribed.clear();
        s.wait(20);
        s.moveMe(20);
        for (FakeChannel& c : s.tab.channels)
            c.subscribed = true;
        s.moveMe(10);
        QVERIFY(g_unsubscribed.isEmpty());
    }

    void familyPlacesFromEveryPosition()
    {
        // two places in the family of 20, both taken: by me (in a sub-channel) and somebody else. I only change places.
        Setup s;
        s.tab.channels[20].maxFamily = 2;
        s.tab.clients.insert(5, {QStringLiteral("A"), QStringLiteral("A="), 20});
        s.tab.clients[1].channel = 22;
        s.wait(20);
        QCOMPARE(g_moves, QList<uint64>{20});
        s.cancel();
        // from outside there is no place
        g_moves.clear();
        s.tab.clients.insert(6, {QStringLiteral("B"), QStringLiteral("B="), 21});
        s.tab.clients[1].channel = 10;
        s.wait(20);
        QVERIFY(g_moves.isEmpty());
        s.cancel();
        // the channel's own limit counts those in the channel itself, wherever I come from
        s.tab.channels[20].maxClients = 1;
        s.tab.channels[20].maxFamily = -1;
        s.tab.clients[1].channel = 22;
        s.wait(20);
        QVERIFY(g_moves.isEmpty());
    }

    void movedWhileTheDialogWasOpen()
    {
        // somebody moved me into the channel while I chose the options: nothing to wait for
        Setup s;
        s.wait(20, [&] { s.tab.clients[1].channel = 20; });
        QVERIFY(printed(QStringLiteral("You are already in Room")));
        QVERIFY(!printed(QStringLiteral("waiting for")));
        QVERIFY(g_moves.isEmpty() && g_subscribed.isEmpty());
    }

    void otherServerWhileTheDialogWasOpen()
    {
        // the tab is on another server when I click OK: its channel 20 is another channel
        Setup s;
        s.wait(20, [&] {
            s.tab.server = QStringLiteral("S2");
            Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);
        });
        QVERIFY(!printed(QStringLiteral("waiting for")));
        QVERIFY(g_moves.isEmpty() && g_subscribed.isEmpty());
    }

    void passwordQuestionClosesWhenThePasswordIsRemoved()
    {
        Setup s;
        s.tab.channels[20].password = true;
        s.wait(20);
        QPointer<QDialog> question = dialog("doa_password");
        QVERIFY(question);
        s.tab.channels[20].password = false;
        s.module.onChannelEdited(1, 20);
        QTRY_VERIFY(!question);
        QCOMPARE(g_moves, QList<uint64>{20});  // nothing to ask any more: joined
        QVERIFY2(!printed(QStringLiteral("cancelled")), qPrintable(g_printed.join('|')));
    }
};
DOA_TEST(JoinModuleTests)
#include "test_join_module.moc"
