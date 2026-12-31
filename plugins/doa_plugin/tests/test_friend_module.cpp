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
#include "modules/notify/friend_notifier.h"

#include <QtTest>

using namespace doa;
using namespace faketabs;

namespace {
ClientMoveEvent move(anyID client, uint64 from, uint64 to, int visibility, ClientMoveEvent::Kind kind = ClientMoveEvent::Move)
{
    ClientMoveEvent ev;
    ev.kind = kind;
    ev.sch = 1;
    ev.clientId = client;
    ev.oldChannel = from;
    ev.newChannel = to;
    ev.visibility = visibility;
    return ev;
}

// one tab, channel 30 is not subscribed; F= is a friend whose leaving is told
struct Setup {
    Scene scene;
    FakeTab& tab;
    FriendNotifierModule module;
    Setup() : tab(scene.addTab(1))
    {
        FakeChannel hidden;
        hidden.name = QStringLiteral("Hidden");
        hidden.subscribed = false;
        tab.channels.insert(30, hidden);
        FriendsConfig c;
        c.friends = {{QStringLiteral("F="), QString()}};
        c.sound = c.tray = false;
        c.notifyLeave = true;
        FriendNotifierModule::save(c);
        module.init();
    }
};
}  // namespace

// Friend Notifier against a simulated TeamSpeak.
class FriendModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void friendWhoComesIntoViewIsRememberedSilently()
    {
        // they were online in a channel I do not see: no "is online" note, but their leaving is told
        Setup s;
        s.tab.clients.insert(5, {QStringLiteral("Ali"), QStringLiteral("F="), 20});
        s.module.onClientMove(move(5, 30, 20, ENTER_VISIBILITY));
        QVERIFY2(g_printed.isEmpty(), qPrintable(g_printed.join('|')));
        s.tab.clients.remove(5);
        s.module.onClientMove(move(5, 20, 0, LEAVE_VISIBILITY));
        QVERIFY(printed(QStringLiteral("Friend Ali left")));
    }

    void renamedFriendLeavesWithTheNewName()
    {
        Setup s;
        s.tab.clients.insert(5, {QStringLiteral("Anna"), QStringLiteral("F="), 20});
        s.module.onClientMove(move(5, 0, 20, ENTER_VISIBILITY));
        s.tab.clients[5].nick = QStringLiteral("Berta");
        s.module.onClientMove(move(5, 20, 0, LEAVE_VISIBILITY));
        QVERIFY2(printed(QStringLiteral("Friend Berta left")), qPrintable(g_printed.join('|')));
    }

    void friendOutOfViewIsForgotten()
    {
        Setup s;
        s.tab.clients.insert(5, {QStringLiteral("Ali"), QStringLiteral("F="), 20});
        s.module.onClientMove(move(5, 0, 20, ENTER_VISIBILITY));
        QVERIFY(printed(QStringLiteral("Friend Ali is online")));
        // into a channel I do not see, where they disconnect unseen; TeamSpeak gives their id to somebody else
        s.tab.clients[5].channel = 30;
        s.module.onClientMove(move(5, 20, 30, LEAVE_VISIBILITY));
        s.tab.clients[5] = {QStringLiteral("Stranger"), QStringLiteral("X="), 20};
        s.module.onClientMove(move(5, 30, 20, ENTER_VISIBILITY));
        s.tab.clients.remove(5);
        s.module.onClientMove(move(5, 20, 0, LEAVE_VISIBILITY));
        QVERIFY2(!printed(QStringLiteral("left")), qPrintable(g_printed.join('|')));
    }

    void strangersCostNoFullRead()
    {
        Setup s;
        s.tab.clients.insert(6, {QStringLiteral("Stranger"), QStringLiteral("X="), 20});
        g_clientReads = 0;
        s.module.onClientMove(move(6, 0, 20, ENTER_VISIBILITY));
        QCOMPARE(g_clientReads, 0);
    }
};
DOA_TEST(FriendModuleTests)
#include "test_friend_module.moc"
