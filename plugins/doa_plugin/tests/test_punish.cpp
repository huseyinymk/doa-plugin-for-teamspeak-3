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

#include "logic/punish_logic.h"

#include <QtTest>

using doa::BanRecord;
using doa::ChannelNode;

class PunishTests : public QObject {
    Q_OBJECT
  private slots:
    void deletableSkipsDefaultAndSubtreesGoWithParents()
    {
        // A{A1}, Default  -> delete A only (A1 goes with it)
        const QList<ChannelNode> ch{{1, 0, false}, {2, 1, false}, {3, 0, true}};
        QCOMPARE(doa::deletableChannels(ch), QList<uint64>{1});
    }

    void deletableKeepsAncestorsOfDefault()
    {
        // B{Default, C}, E  -> B must stay (holds the default channel); delete C and E
        const QList<ChannelNode> ch{{1, 0, false}, {2, 1, true}, {3, 1, false}, {4, 0, false}};
        QCOMPARE(doa::deletableChannels(ch), (QList<uint64>{3, 4}));
    }

    void deletableEmptyWhenOnlyDefault() { QCOMPARE(doa::deletableChannels({{1, 0, true}}), QList<uint64>{}); }

    void undoKeepsFailedIds()
    {
        QCOMPARE(doa::remainingAfterUndo({12, 13, 14}, {"ban #12", "ban #14"}), QList<uint64>{13});
        QCOMPARE(doa::remainingAfterUndo({12}, {"ban #12"}), QList<uint64>{});
    }

    void lastMassBanIsOnlyEverTheLastRun()
    {
        doa::LastMassBan b;
        const QDateTime when = QDateTime::currentDateTime();
        QVERIFY(b.run("S1").ids.isEmpty());
        const int first = b.started("S1", "Ban All", when);
        b.created("S1", first, {11, 12});
        QCOMPARE(b.run("S1").ids, (QList<uint64>{11, 12}));
        const int other = b.started("S2", "Ban All", when);  // per server
        QCOMPARE(b.run("S1").ids.size(), 2);
        const int second = b.started("S1", "Ban Channel", when);
        QVERIFY(b.run("S1").ids.isEmpty());  // the bans of the first run are not "the last ones" any more
        b.created("S1", first, {11, 12});    // a late answer for it (another tab) changes nothing
        QVERIFY(b.run("S1").ids.isEmpty());
        b.created("S1", second, {20});
        QCOMPARE(b.run("S1").ids, QList<uint64>{20});
        QCOMPARE(b.run("S1").title, QString("Ban Channel"));
        b.created("S2", other, {30});
        QCOMPARE(b.run("S2").ids, QList<uint64>{30});
    }

    void newBanIdsAreOnlyMineAndNew()
    {
        const QSet<uint64> before{10, 11};
        const QList<BanRecord> after{{10, 5}, {11, 7}, {12, 5}, {13, 5}, {14, 9}};
        QCOMPARE(doa::newBanIds(before, after, 5), (QList<uint64>{12, 13}));
    }
};
DOA_TEST(PunishTests)

#include "test_punish.moc"
