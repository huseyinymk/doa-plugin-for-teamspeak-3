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

#include "logic/backup/backup_queue.h"
#include "logic/backup/channel_snapshot.h"
#include "logic/backup/recreate_order.h"

#include <QJsonArray>
#include <QtTest>

#include <algorithm>
#include <functional>

using namespace doa;

namespace {
ChannelSnapshot snap(uint64 id, uint64 parent, uint64 order, const QString& name)
{
    ChannelSnapshot s;
    s.id = id;
    s.parent = parent;
    s.order = order;
    s.name = name;
    return s;
}
}  // namespace

class BackupTests : public QObject {
    Q_OBJECT
  private slots:
    void snapshotJsonRoundTrip()
    {
        ChannelSnapshot s = snap(12, 3, 7, QString::fromUtf8("Oda ğüş"));
        s.topic = "topic";
        s.description = "[b]desc[/b]";
        s.phonetic = "oda";
        s.permanent = true;
        s.password = true;
        s.maxUnlimited = false;
        s.maxClients = 32;
        s.codec = 5;
        s.quality = 10;
        s.neededTalkPower = 25;
        s.deleteDelay = 60;
        s.perms = {{142, 10, false, false}, {150, -1, true, true}};
        s.permsKnown = true;
        s.occupants = QStringList{"U1=", "U2="};
        s.deletedBy = "Admin";
        s.path = "Top / Oda";
        s.batch = "b1";
        s.deletedAt = QDateTime(QDate(2026, 11, 24), QTime(1, 2, 3));
        const ChannelSnapshot b = ChannelSnapshot::fromJson(s.toJson());
        QCOMPARE(b.toJson(), s.toJson());
        QCOMPARE(b.perms.size(), 2);
        QCOMPARE(b.perms.at(1).negated, true);
        QCOMPARE(b.name, QString::fromUtf8("Oda ğüş"));
    }

    void snapshotKeepsCodecAndBanner()
    {
        ChannelSnapshot s = snap(5, 0, 0, "Music");
        s.latencyFactor = 3;
        s.codecUnencrypted = 0;
        s.bannerUrl = "https://example.org/b.png";
        s.bannerMode = 2;
        const ChannelSnapshot b = ChannelSnapshot::fromJson(s.toJson());
        QCOMPARE(b.latencyFactor, 3);
        QCOMPARE(b.codecUnencrypted, 0);
        QCOMPARE(b.bannerUrl, QString("https://example.org/b.png"));
        QCOMPARE(b.bannerMode, 2);
        // a copy written by an older version: not known, so nothing is set when it is recreated
        QJsonObject old = s.toJson();
        for (const char* k : {"latencyFactor", "codecUnencrypted", "bannerUrl", "bannerMode"})
            old.remove(QLatin1String(k));
        const ChannelSnapshot o = ChannelSnapshot::fromJson(old);
        QCOMPARE(o.latencyFactor, 1);
        QCOMPARE(o.codecUnencrypted, -1);
        QVERIFY(o.bannerUrl.isEmpty());
    }

    void recreationOrderParentsFirst()
    {
        // 10 (top) > 11 > 12 deleted together, given children first; 5 still exists.
        const QList<ChannelSnapshot> del{snap(12, 11, 0, "C"), snap(11, 10, 0, "B"), snap(10, 0, 5, "A")};
        QCOMPARE(recreationOrder(del, {5}), (QList<uint64>{10, 11, 12}));
    }

    void recreationOrderMissingSibling()
    {
        // Siblings under 1: 21 after 20, 20 after 99 (99 no longer exists) -> 20 first, then 21.
        const QList<ChannelSnapshot> del{snap(21, 1, 20, "Y"), snap(20, 1, 99, "X")};
        QCOMPARE(recreationOrder(del, {1}), (QList<uint64>{20, 21}));
        RecreateContext c;
        c.existing = {1};
        QCOMPARE(orderAfter(snap(20, 1, 99, "X"), c), uint64(0));
        c.existing = {1, 20};
        QCOMPARE(orderAfter(snap(21, 1, 20, "Y"), c), uint64(20));
    }

    void recreationOrderFollowsPredecessorChain()
    {
        // under 1: 30 (recreated now) below 5; 20 (deleted earlier, not recreated) below 30; 40 (recreated now) below 20.
        // 40 must come after 30: its predecessor 20 is gone, so 20's own predecessor counts.
        const QList<ChannelSnapshot> del{snap(40, 1, 20, "D"), snap(30, 1, 5, "C")};
        const QHash<uint64, Placement> known{{20, {1, 30}}};
        QCOMPARE(recreationOrder(del, {1, 5}, known), (QList<uint64>{30, 40}));
        // 20 was a sibling under another parent: no dependency, the given order stays
        QCOMPARE(recreationOrder(del, {1, 5}, {{20, {9, 30}}}), (QList<uint64>{40, 30}));
    }

    void orderAfterWalksPredecessorChain()
    {
        RecreateContext c;
        c.existing = {1, 5};
        c.known = {{20, {1, 21}}, {21, {1, 5}}};
        // 40 was below 20, 20 below 21, 21 below 5 (still there): 40 goes below 5, not to the top
        QCOMPARE(orderAfter(snap(40, 1, 20, "D"), c), uint64(5));
        // a link of the chain under another parent: first
        c.known[21] = {7, 5};
        QCOMPARE(orderAfter(snap(40, 1, 20, "D"), c), uint64(0));
        // the predecessor was recreated in an earlier run (new id 77)
        c.newIds = {{20, 77}};
        c.existing = {1, 77};
        QCOMPARE(orderAfter(snap(40, 1, 20, "D"), c), uint64(77));
        // a cyclic chain ends
        RecreateContext cyc;
        cyc.known = {{20, {1, 21}}, {21, {1, 20}}};
        QCOMPARE(orderAfter(snap(40, 1, 20, "D"), cyc), uint64(0));
    }

    void parentFoundByIdMapThenPath()
    {
        ChannelSnapshot s = snap(12, 11, 0, "Leaf");
        s.path = "Top / Mid / Leaf";
        RecreateContext c;
        c.existing = {11};
        QCOMPARE(parentFor(s, c), uint64(11));  // still there
        c.existing = {50};
        c.newIds = {{11, 50}};
        QCOMPARE(parentFor(s, c), uint64(50));  // recreated in an earlier run
        c.existing = {60};
        c.newIds = {{11, 50}, {50, 60}};
        QCOMPARE(parentFor(s, c), uint64(60));  // …and recreated once more
        c.newIds.clear();
        c.existing = {70, 71};
        c.paths = {{70, "Top / Mid"}, {71, "Top"}};
        QCOMPARE(parentFor(s, c), uint64(70));  // a channel at the parent's place (created by hand)
        c.paths = {{71, "Top"}};
        QCOMPARE(parentFor(s, c), uint64(0));  // nothing: top level
        QCOMPARE(parentFor(snap(3, 0, 0, "Root"), c), uint64(0));
        ChannelSnapshot slash = snap(13, 11, 0, "a / b");  // " / " inside a name
        slash.path = "Top / a / b";
        c.paths = {{71, "Top"}};
        QCOMPARE(parentFor(slash, c), uint64(71));
    }

    void iconRestoredWithoutPermissionList()
    {
        ChannelSnapshot s = snap(1, 0, 0, "Room");
        s.iconId = 3000000000LL;  // icon ids are unsigned 32-bit (CRC32)
        s.permsKnown = false;
        const QList<ChannelPerm> p = permsToRestore(s, 142);
        QCOMPARE(p.size(), 1);
        QCOMPARE(p.first().id, 142u);
        QCOMPARE(static_cast<quint32>(p.first().value), 3000000000u);
        // the list was read and has the icon: not twice
        s.permsKnown = true;
        s.perms = {{142, static_cast<int>(3000000000u), false, false}, {150, 5, false, false}};
        QCOMPARE(permsToRestore(s, 142).size(), 2);
        // no icon, or its permission id unknown: only the saved ones
        s.iconId = 0;
        QCOMPARE(permsToRestore(s, 142), s.perms);
        s.iconId = 7;
        s.permsKnown = false;
        QVERIFY(permsToRestore(s, 0).isEmpty());
    }

    void channelPathsAndRecreatedMap()
    {
        const QHash<uint64, QPair<uint64, QString>> tree{{1, {0, "Top"}}, {2, {1, "Mid"}}, {3, {2, "Leaf"}}};
        const QHash<uint64, QString> p = channelPaths(tree);
        QCOMPARE(p.value(3), QString("Top / Mid / Leaf"));
        QCOMPARE(p.value(1), QString("Top"));
        QList<QPair<uint64, uint64>> map{{1, 10}, {2, 20}};
        rememberRecreated(map, {{1, 11}}, 2);
        QCOMPARE(map, (QList<QPair<uint64, uint64>>{{2, 20}, {1, 11}}));  // an old id once, newest last
        rememberRecreated(map, {{3, 30}}, 2);
        QCOMPARE(map, (QList<QPair<uint64, uint64>>{{1, 11}, {3, 30}}));  // the oldest pair goes
    }

    void recreationOrderLongChainIsIterative()
    {
        // 20 000 siblings, each shown below the previous one, given last first: no recursion per sibling (stack)
        QList<ChannelSnapshot> del;
        for (uint64 i = 0; i < 20000; ++i)
            del.prepend(snap(100 + i, 1, i == 0 ? 0 : 99 + i, "c"));
        const QList<uint64> order = recreationOrder(del, {1});
        QCOMPARE(order.size(), 20000);
        for (int i = 0; i < order.size(); ++i)
            QCOMPARE(order.at(i), uint64(100 + i));
    }

    void backupQueueThrottles()
    {
        BackupQueue q(4);
        for (uint64 c = 1; c <= 10; ++c)
            q.enqueue(c);
        q.enqueue(3);  // already queued: once
        QList<uint64> first;
        while (const auto n = q.next(0))
            first << *n;
        QCOMPARE(first, (QList<uint64>{1, 2, 3, 4}));  // 4 per second
        QVERIFY(!q.next(999).has_value());
        q.enqueue(2);  // outstanding: not again
        QCOMPARE(q.next(1001).value_or(0), uint64(5));
        q.done(2);
        q.enqueue(2);  // done: may be asked again
        int rest = 0;
        for (qint64 t = 2000; !q.idle() && t < 10000; t += 1000)
            while (const auto n = q.next(t)) {
                q.done(*n);
                ++rest;
            }
        QCOMPARE(rest, 6);  // 6..10 and 2
    }

    void neededChannelsGoBeforeARefresh()
    {
        BackupQueue q(1);
        for (uint64 c = 1; c <= 4; ++c)
            q.enqueueRefresh(c);  // complete copies, asked again now and then
        q.enqueueRefresh(1);      // once
        QVERIFY(q.needed().isEmpty());  // nothing anybody must wait for
        QCOMPARE(q.next(0).value_or(0), uint64(1));
        q.enqueue(9);  // a new channel
        q.enqueue(3);  // changed meanwhile: needed now, not a refresh any more
        q.enqueueFirst(8);  // "Backup This Channel Now"
        QCOMPARE(q.needed(), (QSet<uint64>{3, 8, 9}));
        QList<uint64> order;
        for (qint64 t = 2000; order.size() < 5; t += 2000)
            order << q.next(t).value_or(0);
        QCOMPARE(order, (QList<uint64>{8, 9, 3, 2, 4}));
        QVERIFY(!q.next(60000).has_value());
        q.done(8);
        q.unanswered(9);  // stays needed…
        q.done(3);
        QCOMPARE(q.needed(), QSet<uint64>{9});
        QVERIFY(!q.next(70000).has_value());
        q.retryNeeded();  // …and is asked again
        QCOMPARE(q.next(80000).value_or(0), uint64(9));
        // flooding: back to where each came from
        q.askAgain(9);
        q.askAgain(2);
        QCOMPARE(q.needed(), QSet<uint64>{9});
        QCOMPARE(q.next(90000).value_or(0), uint64(9));
        QCOMPARE(q.next(92000).value_or(0), uint64(2));
        // a deleted channel is neither asked for nor waited for
        q.enqueue(5);
        q.remove(5);
        QVERIFY(!q.needed().contains(5));
        QVERIFY(!q.next(100000).has_value());
    }

    void sameCopyIgnoresOnlyTheTime()
    {
        const ChannelSnapshot a = snap(12, 3, 7, "Room");
        ChannelSnapshot b = a;
        b.taken = QDateTime::currentDateTime();
        QVERIFY(sameCopy(a, b));
        // every other field counts
        const QList<std::function<void(ChannelSnapshot&)>> changes{
            [](ChannelSnapshot& s) { s.parent = 1; },         [](ChannelSnapshot& s) { s.order = 1; },          [](ChannelSnapshot& s) { s.name = "x"; },
            [](ChannelSnapshot& s) { s.topic = "x"; },        [](ChannelSnapshot& s) { s.description = "x"; },  [](ChannelSnapshot& s) { s.phonetic = "x"; },
            [](ChannelSnapshot& s) { s.permanent = true; },   [](ChannelSnapshot& s) { s.semiPermanent = true; }, [](ChannelSnapshot& s) { s.password = true; },
            [](ChannelSnapshot& s) { s.maxUnlimited = false; }, [](ChannelSnapshot& s) { s.familyUnlimited = false; }, [](ChannelSnapshot& s) { s.familyInherited = true; },
            [](ChannelSnapshot& s) { s.codec = 1; },          [](ChannelSnapshot& s) { s.quality = 1; },        [](ChannelSnapshot& s) { s.maxClients = 3; },
            [](ChannelSnapshot& s) { s.maxFamilyClients = 3; }, [](ChannelSnapshot& s) { s.neededTalkPower = 3; }, [](ChannelSnapshot& s) { s.deleteDelay = 3; },
            [](ChannelSnapshot& s) { s.latencyFactor = 3; },  [](ChannelSnapshot& s) { s.codecUnencrypted = 1; }, [](ChannelSnapshot& s) { s.bannerUrl = "x"; },
            [](ChannelSnapshot& s) { s.bannerMode = 1; },     [](ChannelSnapshot& s) { s.iconId = 1; },         [](ChannelSnapshot& s) { s.permsKnown = true; },
            [](ChannelSnapshot& s) { s.perms = {{1, 2, false, false}}; }};
        for (int i = 0; i < changes.size(); ++i) {
            ChannelSnapshot c = a;
            changes.at(i)(c);
            QVERIFY2(!sameCopy(a, c), qPrintable(QString::number(i)));
        }
        // a field added later must be compared too: id, taken and the ones above are everything a copy saves
        QCOMPARE(a.toJson().size(), changes.size() + 2);
    }

    void expandSelectionAddsParentsAndChildren()
    {
        const QDateTime t(QDate(2026, 11, 24), QTime(12, 0, 0));
        auto del = [&](uint64 id, uint64 parent, int secs) {
            ChannelSnapshot s = snap(id, parent, 0, QString::number(id));
            s.deletedAt = t.addSecs(secs);
            return s;
        };
        // 1 > 2 > 3 deleted together; 4 (child of 1) deleted an hour earlier; 9 an unrelated channel; 5 exists.
        const QList<ChannelSnapshot> d{del(4, 1, -3600), del(1, 5, 0), del(2, 1, 0), del(3, 2, 1), del(9, 0, 0)};
        // Child 3 selected: its deleted parents 2 and 1 come too (1's parent 5 still exists).
        QCOMPARE(expandSelection(d, {3}, {5}), (QList<int>{1, 2, 3}));
        // Parent 1 selected: the sub-channels deleted with it come too, not 4 (deleted at another time).
        QCOMPARE(expandSelection(d, {1}, {5}), (QList<int>{1, 2, 3}));
        // A parent that exists again is not added.
        QCOMPARE(expandSelection(d, {3}, {5, 2}), (QList<int>{3}));
    }

    void trimKeepsLatestDeleteAllBatch()
    {
        // 120 channels of one Delete All run + 10 older single deletions; cap 50
        QList<ChannelSnapshot> d;
        for (int i = 0; i < 10; ++i)
            d << snap(1000 + i, 0, 0, "old");
        for (int i = 0; i < 120; ++i) {
            ChannelSnapshot s = snap(i + 1, 0, 0, "b");
            s.batch = "run1";
            d << s;
        }
        trimDeleted(d, 50, "run1");
        QCOMPARE(d.size(), 130);  // the whole run stays restorable; it takes no place of the others
        for (int i = 0; i < 60; ++i) {
            d << snap(2000 + i, 0, 0, "new");
            trimDeleted(d, 50, "run1");
            QCOMPARE(d.last().id, uint64(2000 + i));  // what is deleted now is kept, however long the run was
        }
        QCOMPARE(d.size(), 170);
        QCOMPARE(std::count_if(d.cbegin(), d.cend(), [](const ChannelSnapshot& s) { return s.batch == "run1"; }), 120);
        // without a protected run: the newest 50
        QList<ChannelSnapshot> e;
        for (int i = 0; i < 60; ++i)
            e << snap(i + 1, 0, 0, "x");
        trimDeleted(e, 50, QString());
        QCOMPARE(e.size(), 50);
        QCOMPARE(e.first().id, uint64(11));
        // a protected run plus newer singles: singles fill up to the cap, oldest singles first out
        QList<ChannelSnapshot> f;
        for (int i = 0; i < 40; ++i) {
            ChannelSnapshot s = snap(i + 1, 0, 0, "b");
            s.batch = "run2";
            f << s;
        }
        for (int i = 0; i < 60; ++i)
            f << snap(500 + i, 0, 0, "s");
        trimDeleted(f, 50, "run2");
        QCOMPARE(f.size(), 90);
        QCOMPARE(f.last().id, uint64(559));
        QCOMPARE(std::count_if(f.cbegin(), f.cend(), [](const ChannelSnapshot& s) { return s.batch == "run2"; }), 40);
    }

    void permissionErrorsOnlyStopPermissionBackup()
    {
        QVERIFY(isPermissionError(ERROR_permissions_client_insufficient, 0));
        QVERIFY(isPermissionError(0x0a00 /* any permission error */, 0));
        QVERIFY(isPermissionError(ERROR_ok + 1, 142));  // the server named a failed permission
        QVERIFY(!isPermissionError(ERROR_channel_invalid_id, 0));  // the channel was deleted meanwhile
        QVERIFY(!isPermissionError(ERROR_client_is_flooding, 0));
    }

    void backupQueueRemoveAndSlowDown()
    {
        BackupQueue q(4);
        for (uint64 c = 1; c <= 6; ++c)
            q.enqueue(c);
        QCOMPARE(q.next(0).value_or(0), uint64(1));
        q.remove(1);  // outstanding, then deleted
        q.remove(2);  // waiting, then deleted
        QVERIFY(!q.isOutstanding(1));
        QCOMPARE(q.next(0).value_or(0), uint64(3));
        q.slowDown();  // flood error: half the rate (4 -> 2), never below 1
        QCOMPARE(q.perSecond(), 2);
        q.slowDown();
        q.slowDown();
        QCOMPARE(q.perSecond(), 1);
        QVERIFY(!q.next(500).has_value());  // 2 sent in the last second already, limit now 1
        QCOMPARE(q.next(1001).value_or(0), uint64(4));
    }

    void createdChannelMatchesNameAndParent()
    {
        QVERIFY(createdMatches("Room", 0, "Room", 0));
        QVERIFY(!createdMatches("Room", 0, "RoomB", 0));  // a late answer for the previous item
        QVERIFY(!createdMatches("Room", 5, "Room", 0));
    }

    void temporaryChannelsRecreatedSemiPermanent()
    {
        ChannelSnapshot t = snap(1, 0, 0, "Temp");
        t.permanent = false;
        t.semiPermanent = false;
        QVERIFY(forRecreation(t).semiPermanent);
        ChannelSnapshot p = snap(2, 0, 0, "Perm");
        p.permanent = true;
        QVERIFY(forRecreation(p).permanent && !forRecreation(p).semiPermanent);
    }

    void deleteAllWaitCancelsAndAsks()
    {
        QCOMPARE(deleteAllGate(0, 0, 60000, false), GateStep::Proceed);
        QCOMPARE(deleteAllGate(5, 1000, 60000, false), GateStep::Wait);
        QCOMPARE(deleteAllGate(5, 1000, 60000, true), GateStep::Cancelled);
        QCOMPARE(deleteAllGate(5, 60000, 60000, false), GateStep::Ask);  // never deletes on its own with copies missing
    }

    void remapChannelIdsRulesAndArrays()
    {
        const QJsonObject rules{{"10", QJsonObject{{"enabled", true}}}, {"20", QJsonObject{{"enabled", false}}}};
        const QJsonObject r = remapChannelIds(rules, {{10, 110}});
        QVERIFY(r.contains("110"));
        QVERIFY(!r.contains("10"));
        QVERIFY(r.contains("20"));
        QCOMPARE(r.value("110").toObject().value("enabled").toBool(), true);
        const QJsonArray a = remapIdArray(QJsonArray{10.0, 30.0}, {{10, 110}});
        QCOMPARE(a.at(0).toDouble(), 110.0);
        QCOMPARE(a.at(1).toDouble(), 30.0);
    }
};
DOA_TEST(BackupTests)
#include "test_backup.moc"
