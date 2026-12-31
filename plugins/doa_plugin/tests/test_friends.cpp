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

#include "logic/friends/friend_list.h"

#include <QtTest>

using namespace doa;

class FriendTests : public QObject {
    Q_OBJECT
  private slots:
    void friendNotifyOncePerMinuteAcrossTabs()
    {
        QHash<QString, qint64> last;
        QVERIFY(shouldNotify("U1=", 0, last));
        QVERIFY(!shouldNotify("U1=", 30000, last));  // the same join seen from my second tab
        QVERIFY(shouldNotify("U2=", 30000, last));   // another friend
        QVERIFY(shouldNotify("U1=", 60001, last));
    }

    void friendNotifyLimitIsPerServer()
    {
        // two tabs on server A see one join: one note; the same friend joining server B is another note
        QHash<QString, qint64> last;
        QVERIFY(shouldNotify(friendNotifyKey("A", "U1=", true), 0, last));
        QVERIFY(!shouldNotify(friendNotifyKey("A", "U1=", true), 1000, last));
        QVERIFY(shouldNotify(friendNotifyKey("B", "U1=", true), 2000, last));
        QVERIFY(shouldNotify(friendNotifyKey("A", "U1=", false), 3000, last));  // leaving is another note
    }

    void sightingsFollowTeamSpeaksVisibility()
    {
        QCOMPARE(sightingOf(0, 20, ENTER_VISIBILITY, false), Sighting::Joined);
        QCOMPARE(sightingOf(0, 20, ENTER_VISIBILITY, true), Sighting::CameInView);    // I subscribed to their channel
        QCOMPARE(sightingOf(30, 20, ENTER_VISIBILITY, false), Sighting::CameInView);  // from a channel I do not see
        QCOMPARE(sightingOf(10, 20, RETAIN_VISIBILITY, false), Sighting::None);
        QCOMPARE(sightingOf(20, 30, LEAVE_VISIBILITY, false), Sighting::OutOfView);   // into a channel I do not see
        QCOMPARE(sightingOf(20, 0, LEAVE_VISIBILITY, true), Sighting::OutOfView);     // I unsubscribed
        QCOMPARE(sightingOf(20, 0, LEAVE_VISIBILITY, false), Sighting::Left);
    }

    void presenceForgetsAReusedClientId()
    {
        FriendPresence p;
        // a friend became invisible by unsubscribing (no leave), then TeamSpeak gives the id to someone else
        p.appeared(1, 5, "F=", "Friend", true);
        p.forget(1, 5);
        p.appeared(1, 5, "X=", "Stranger", false);
        QVERIFY(!p.left(1, 5));  // no "Friend left" for the stranger
        // a stale entry under the same id is replaced by the newest appearance
        p.appeared(1, 7, "F=", "Friend", true);
        p.appeared(1, 7, "F=", "Friend (2)", true);
        const auto who = p.left(1, 7);
        QVERIFY(who);
        QCOMPARE(who->uid, QString("F="));
        QCOMPARE(who->nickname, QString("Friend (2)"));
        QVERIFY(!p.left(1, 7));  // only once
        // a friend's id reused by a stranger without any leave in between (missed event)
        p.appeared(1, 8, "F=", "Friend", true);
        p.appeared(1, 8, "Y=", "Someone", false);
        QVERIFY(!p.left(1, 8));
    }

    void presenceDropsRemovedFriendsAndClosedTabs()
    {
        FriendPresence p;
        p.appeared(1, 5, "F=", "Friend", true);
        p.appeared(2, 9, "F=", "Friend", true);
        p.appeared(2, 3, "G=", "Other", true);
        p.forgetUid("F=");  // removed from the friends
        QVERIFY(!p.left(1, 5));
        QVERIFY(!p.left(2, 9));
        p.clearTab(2);
        QVERIFY(!p.left(2, 3));
    }

    void friendListRoundTripKeepsOrderAndDropsDuplicates()
    {
        FriendsConfig c;
        c.friends = {{" U1= ", " Ali "}, {"U2=", ""}, {"U1=", "again"}, {"", "nobody"}};
        c.sound = false;
        c.notifyLeave = true;
        const FriendsConfig back = FriendsConfig::fromJson(c.toJson());
        QCOMPARE(back.friends.size(), 2);
        QCOMPARE(back.friends.at(0).uid, QString("U1="));
        QCOMPARE(back.friends.at(0).label, QString("Ali"));
        QCOMPARE(back.friends.at(1).uid, QString("U2="));
        QVERIFY(!back.sound);
        QVERIFY(back.notifyLeave);
        QVERIFY(back.chatLine);  // default on
        QVERIFY(back.isFriend("U2="));
        QVERIFY(!back.isFriend("U3="));
        QCOMPARE(back.labelFor("U1=", "Nick"), QString("Ali"));
        QCOMPARE(back.labelFor("U2=", "Nick"), QString("Nick"));  // no label: the nickname
    }
};
DOA_TEST(FriendTests)
#include "test_friends.moc"
