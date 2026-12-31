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

#include "logic/protection/group_lists.h"


#include "logic/ban_duration.h"
#include "logic/group_parse.h"
#include "logic/talk_power.h"
#include "logic/target_selection.h"
#include "logic/text_split.h"

#include <QtTest>

using doa::TargetClient;
using doa::TargetSelection;

class LogicTests : public QObject {
    Q_OBJECT
  private slots:
    void splitShortUnchanged() { QCOMPARE(doa::splitMessage("hello", 100), QStringList{"hello"}); }
    void splitEmptyGivesNothing() { QCOMPARE(doa::splitMessage("", 100), QStringList{}); }
    void splitPrefersNewlineThenSpace() { QCOMPARE(doa::splitMessage("aaa bbb\nccc", 8), (QStringList{"aaa bbb", "ccc"})); }
    void splitAtSpace() { QCOMPARE(doa::splitMessage("aaa bbb ccc", 7), (QStringList{"aaa bbb", "ccc"})); }
    void splitRespectsUtf8Boundaries()
    {
        const QString g = QString::fromUtf8("\xC4\x9F");  // ğ (2 UTF-8 bytes)
        QCOMPARE(doa::splitMessage(g.repeated(5), 5), (QStringList{g.repeated(2), g.repeated(2), g}));
    }
    void splitHardCutsLongWord() { QCOMPARE(doa::splitMessage("abcdefghij", 4), (QStringList{"abcd", "efgh", "ij"})); }

    void parseIdListIgnoresGarbage() { QCOMPARE(doa::parseIdList("6, 2,,x,12"), (QList<uint64>{6, 2, 12})); }
    void parseIdListNoSubstringMatch() { QVERIFY(!doa::parseIdList("12").contains(2)); }

    void banSecondsDays() { QCOMPARE(doa::banSeconds(3, doa::DurationUnit::Days, false), uint64(259200)); }
    void banSecondsMinutes() { QCOMPARE(doa::banSeconds(5, doa::DurationUnit::Minutes, false), uint64(300)); }
    void unshownStoredGroupsAreKept()
    {
        // stored {5, 9}; the page showed only 5 and 7 (9 not loaded yet), the user ticked 7
        QCOMPARE(doa::mergeShownGroups({5, 9}, {5, 7}, {7}), (QList<uint64>{7, 9}));
        QCOMPARE(doa::mergeShownGroups({}, {5}, {5}), (QList<uint64>{5}));
    }
    void banSecondsPermanentIsZero() { QCOMPARE(doa::banSeconds(5, doa::DurationUnit::Minutes, true), uint64(0)); }
    void banSecondsNeverPermanentByMistake()
    {
        // 0 seconds means "permanent" to TeamSpeak: a bad amount or unit must not turn into that
        QVERIFY(doa::banSeconds(0, doa::DurationUnit::Minutes, false) > 0);
        QVERIFY(doa::banSeconds(-3, doa::DurationUnit::Days, false) > 0);
        QVERIFY(doa::banSeconds(2, static_cast<doa::DurationUnit>(-1), false) > 0);
        QVERIFY(doa::banSeconds(2, static_cast<doa::DurationUnit>(9), false) > 0);
    }
    void splitKeepsFourByteCharactersWhole()
    {
        const QString e = QString::fromUtf8("\xF0\x9F\x98\x80");  // 😀, 4 bytes, a surrogate pair
        QCOMPARE(doa::splitMessage(e.repeated(3), 8), (QStringList{e.repeated(2), e}));
        QCOMPARE(doa::splitMessage("a" + e + "b", 5), (QStringList{"a" + e, "b"}));
        const QString mixed = QString::fromUtf8("ğ€") + e + "x " + e + e + QString::fromUtf8("€ğ") + "word " + e;
        for (int limit : {4, 5, 7, 9, 13})
            for (const QString& part : doa::splitMessage(mixed, limit)) {
                QVERIFY(part.toUtf8().size() <= limit);
                QVERIFY(!part.isEmpty() && !part.back().isHighSurrogate() && !part.front().isLowSurrogate());
            }
    }

    void selectionTrustedStartUnchecked()
    {
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}, {2, "U2", "B", 10, true}});
        QVERIFY(s.isChecked(1));
        QVERIFY(!s.isChecked(2));
        QCOMPARE(s.checkedIds(), QList<anyID>{1});
    }
    void selectionUpsertKeepsManualChoice()
    {
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}});
        s.setChecked(1, false);
        s.upsert({1, "U1", "A2", 11, false});
        QVERIFY(!s.isChecked(1));
        QCOMPARE(s.client(1).channelId, uint64(11));
    }
    void selectionReusedIdIsANewcomer()
    {
        // a client left and someone else got the same ID before the next refresh: the old tick says nothing about them
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}, {2, "U2", "B", 10, true}});
        s.setChecked(1, false);
        s.setChecked(2, true);  // a trusted client ticked by hand
        s.upsert({1, "U9", "New", 10, false});
        QVERIFY(s.isChecked(1));  // like every newcomer
        s.upsert({2, "U8", "Friend", 10, true});
        QVERIFY(!s.isChecked(2));  // trusted newcomers start unticked
        QCOMPARE(s.clients().size(), 2);
    }
    void selectionRemembersWhoWasUnticked()
    {
        // the window is open and I unticked A; A loses the connection (or leaves the channel the window is about) and is
        // back, perhaps with another ID: still not a target
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}, {2, "U2", "B", 10, false}});
        s.setChecked(1, false);
        s.remove(1);
        s.remove(2);
        s.upsert({1, "U1", "A", 10, false});
        QVERIFY(!s.isChecked(1));
        s.remove(1);
        s.upsert({7, "U1", "A", 10, false});
        QVERIFY(!s.isChecked(7));
        s.upsert({2, "U2", "B", 10, false});
        QVERIFY(s.isChecked(2));  // was ticked when it left: like every newcomer
        // ticked again by hand: forgotten
        s.setChecked(7, true);
        s.remove(7);
        s.upsert({7, "U1", "A", 10, false});
        QVERIFY(s.isChecked(7));
        // another window starts over
        s.setChecked(7, false);
        s.remove(7);
        s.reset({{7, "U1", "A", 10, false}});
        QVERIFY(s.isChecked(7));
    }
    void selectionNewcomerChecked()
    {
        TargetSelection s;
        s.reset({});
        s.upsert({3, "U3", "C", 10, false});
        s.upsert({4, "U4", "D", 10, true});
        QVERIFY(s.isChecked(3));
        QVERIFY(!s.isChecked(4));
    }
    void selectionNewcomersAfterSelectNone()
    {
        // "Select None", then one ticked by hand = only this one: who comes later is not added by itself
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}, {2, "U2", "B", 10, false}, {3, "U3", "C", 10, false}});
        s.remove(3);  // left while everybody was ticked
        s.setAll(false);
        s.setChecked(1, true);
        s.upsert({4, "U4", "D", 10, false});
        s.upsert({3, "U3", "C", 10, false});
        QCOMPARE(s.checkedIds(), QList<anyID>{1});
        s.remove(1);  // the one meant loses the connection and is back
        s.upsert({9, "U1", "A", 10, false});
        QCOMPARE(s.checkedIds(), QList<anyID>{9});
        s.setAll(true);  // everybody again: also who comes
        s.upsert({5, "U5", "E", 10, false});
        QVERIFY(s.isChecked(5));
    }
    void talkPowerOnlyForClientsWhoCannotTalk()
    {
        QVERIFY(doa::needsTalkPower(/*talkPower*/ 0, /*isTalker*/ false, /*needed*/ 20));
        QVERIFY(!doa::needsTalkPower(75, false, 20));  // already strong enough (server answers "invalid parameter")
        QVERIFY(!doa::needsTalkPower(0, true, 20));    // already granted
        QVERIFY(!doa::needsTalkPower(0, false, 0));    // channel not moderated
    }

    void selectionBecomingTrustedUnticks()
    {
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}});
        QVERIFY(s.isChecked(1));
        s.upsert({1, "U1", "A", 10, true});
        QVERIFY(!s.isChecked(1));
    }

    void selectionCounts()
    {
        TargetSelection s;
        s.reset({{1, "U1", "A", 10, false}, {2, "U2", "B", 10, true}, {3, "U3", "C", 10, false}});
        s.setChecked(3, false);
        QCOMPARE(s.checkedCount(), 1);
        QCOMPARE(s.excludedCount(), 2);
        s.remove(1);
        QCOMPARE(s.checkedCount(), 0);
        s.setAll(true);
        QCOMPARE(s.checkedCount(), 1);  // Select All leaves trusted clients out
        s.setChecked(2, true);          // a trusted client can still be ticked by hand
        QCOMPARE(s.checkedCount(), 2);
    }
};
DOA_TEST(LogicTests)

#include "test_logic.moc"
