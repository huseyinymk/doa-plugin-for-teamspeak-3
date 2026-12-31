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

#include "logic/channels/join_when_free.h"
#include "logic/clients/old_self.h"

#include <QtTest>

using namespace doa;

class JoinTests : public QObject {
    Q_OBJECT
  private slots:
    void channelFamilyFromOneParentMap()
    {
        // 1 ─ 2 ─ 4 ─ 6, 1 ─ 3, 5 (another root): the family of 2 is 2, 4, 6
        const QHash<uint64, uint64> parentOf{{1, 0}, {2, 1}, {3, 1}, {4, 2}, {5, 0}, {6, 4}};
        QCOMPARE(channelFamily(2, parentOf), (QSet<uint64>{2, 4, 6}));
        QCOMPARE(channelFamily(1, parentOf), (QSet<uint64>{1, 2, 3, 4, 6}));
        QCOMPARE(channelFamily(5, parentOf), (QSet<uint64>{5}));
        QCOMPARE(channelFamily(9, parentOf), (QSet<uint64>{9}));  // unknown channel: only itself
        // a broken map with a cycle ends
        QCOMPARE(channelFamily(7, {{7, 8}, {8, 7}}), (QSet<uint64>{7, 8}));
    }

    void waitGivesBackOnlyItsOwnSubscriptions()
    {
        const auto sorted = [](QList<quint64> l) {
            std::sort(l.begin(), l.end());
            return l;
        };
        QHash<quint64, bool> all{{1, true}, {2, false}, {3, false}, {4, true}, {9, false}};
        const QSet<quint64> family{2, 3, 4};
        WaitSubscriptions w;
        QCOMPARE(sorted(w.request(family, all)), (QList<quint64>{2, 3}));  // 4 is subscribed already: not DOA's
        QVERIFY(w.request(family, all).isEmpty());                         // asked once; TeamSpeak takes a moment
        all[2] = all[3] = true;
        QVERIFY(w.request(family, all).isEmpty());
        // the user unsubscribes 3 by hand: left alone, neither subscribed again nor given back
        all[3] = false;
        QVERIFY(w.request(family, all).isEmpty());
        all[3] = true;  // … and subscribes to it again: theirs
        // a new sub-channel, and the limit goes away: only the channel itself is counted
        all.insert(5, false);
        QCOMPARE(w.request({2, 3, 4, 5}, all), QList<quint64>{5});
        all[5] = true;
        QCOMPARE(w.giveBack({2}, all), QList<quint64>{5});
        QCOMPARE(w.giveBack({}, all), QList<quint64>{2});
        QVERIFY(w.giveBack({}, all).isEmpty());  // once

        // subscribed to all channels meanwhile: nothing is taken away
        WaitSubscriptions s;
        all = {{1, true}, {2, false}, {9, false}};
        QCOMPARE(s.request({2}, all), QList<quint64>{2});
        all = {{1, true}, {2, true}, {9, true}};
        QVERIFY(s.giveBack({}, all).isEmpty());

        // the target was the only channel not subscribed: DOA's own subscription, given back; a deleted one is not
        WaitSubscriptions o;
        all = {{1, true}, {2, false}, {3, false}};
        QCOMPARE(sorted(o.request({2, 3}, all)), (QList<quint64>{2, 3}));
        all = {{1, true}, {2, true}};
        QCOMPARE(o.giveBack({}, all), QList<quint64>{2});
    }

    void joinWhenFreeDecision()
    {
        JoinTarget t;
        t.unlimited = false;
        t.maxClients = 2;
        t.clients = 2;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::WaitForSpace);  // full
        t.clients = 1;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::JoinNow);  // 2/2 -> 1/2
        // family limit (channel + sub-channels)
        t.familyUnlimited = false;
        t.maxFamily = 5;
        t.familyClients = 5;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::WaitForSpace);
        t.familyClients = 4;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::JoinNow);
        // password: ask first, or wait until it is removed
        t.password = true;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::AskPassword);
        QCOMPARE(joinWhenFree(t, true, false), JoinStep::WaitPasswordRemoved);
        t.passwordKnown = true;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::JoinNow);
        // join power refused by the server
        t.joinPowerDenied = true;
        QCOMPARE(joinWhenFree(t, false, false), JoinStep::WarnJoinPower);
        QCOMPARE(joinWhenFree(t, false, true), JoinStep::WaitJoinPower);
        // unlimited
        JoinTarget u;
        u.clients = 999;
        QCOMPARE(joinWhenFree(u, false, false), JoinStep::JoinNow);
    }

    void oldSelvesAndNicknameRestore()
    {
        QList<ClientInfo> clients;
        ClientInfo a;
        a.id = 5;
        a.uid = "ME=";
        a.nickname = "Hüseyin";
        ClientInfo b = a;
        b.id = 9;
        b.nickname = "Hüseyin1";
        ClientInfo c;
        c.id = 7;
        c.uid = "OTHER=";
        ClientInfo q = a;
        q.id = 11;
        q.isQuery = true;
        clients << a << b << c << q;
        // I am 9 (TeamSpeak renamed me); 5 is a ghost of mine; 11 is a ServerQuery login with my identity: not kicked
        QCOMPARE(oldSelves(clients, "ME=", {9}), (QList<anyID>{5}));
        QCOMPARE(oldSelves(clients, "ME=", {9, 5}), QList<anyID>{});  // 5 is my other tab
        QCOMPARE(restoredNickname(QString::fromUtf8("Hüseyin1"), QString::fromUtf8("Hüseyin")), QString::fromUtf8("Hüseyin"));
        QCOMPARE(restoredNickname("Ali12", "Ali"), QString("Ali"));
        QCOMPARE(restoredNickname("Ali", "Ali"), QString());   // nothing to do
        QCOMPARE(restoredNickname("Alix", "Ali"), QString());  // not TeamSpeak's number suffix
        QCOMPARE(restoredNickname("Bob1", "Ali"), QString());
    }

    void confirmedGhostsKeepsOnlyUnchangedGhosts()
    {
        const auto client = [](anyID id, const char* uid, const char* nick) {
            ClientInfo c;
            c.id = id;
            c.uid = uid;
            c.nickname = nick;
            return c;
        };
        // seen when my tab became established: 5 (my identity, "Me")
        const QList<QPair<anyID, QString>> before{{5, "Me"}};
        // still there, unchanged -> kick
        QCOMPARE(confirmedGhosts(before, {client(5, "ME=", "Me"), client(9, "ME=", "Me1")}, "ME=", {9}), QList<anyID>{5});
        // the id now belongs to a stranger (ghost timed out, id reused) -> never
        QCOMPARE(confirmedGhosts(before, {client(5, "OTHER=", "Me"), client(9, "ME=", "Me1")}, "ME=", {9}), QList<anyID>{});
        // a connection with my identity that came after mine (not in `before`): not "old" -> never
        QCOMPARE(confirmedGhosts(before, {client(5, "ME=", "Me"), client(12, "ME=", "Me2"), client(9, "ME=", "Me1")}, "ME=", {9}), QList<anyID>{5});
        // 5 became one of my tabs meanwhile -> never
        QCOMPARE(confirmedGhosts(before, {client(5, "ME=", "Me"), client(9, "ME=", "Me1")}, "ME=", {9, 5}), QList<anyID>{});
    }

    void joinBackoffAfterFullRefusal()
    {
        QCOMPARE(nextJoinBackoffMs(0), 5000LL);
        QCOMPARE(nextJoinBackoffMs(5000), 10000LL);
        QCOMPARE(nextJoinBackoffMs(80000), 120000LL);  // capped at 2 minutes
        QCOMPARE(nextJoinBackoffMs(120000), 120000LL);
    }
};
DOA_TEST(JoinTests)
#include "test_join.moc"
