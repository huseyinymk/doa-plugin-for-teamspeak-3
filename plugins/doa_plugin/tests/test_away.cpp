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

#include "logic/away/auto_reply.h"
#include "logic/away/away_logic.h"

#include <QtTest>

using namespace doa;

class AwayTests : public QObject {
    Q_OBJECT
  private slots:
    void shouldBeAwayIdleLockManual()
    {
        AwayConfig c;
        c.autoAway = true;
        c.idleMinutes = 10;
        c.onLock = true;
        QVERIFY(!shouldBeAway(c, {599, false, false, false}));
        QVERIFY(shouldBeAway(c, {600, false, false, false}));  // 10 minutes idle
        QVERIFY(shouldBeAway(c, {5, true, false, false}));     // Windows locked
        QVERIFY(shouldBeAway(c, {0, false, true, false}));     // "Set Away" by hand in DOA: input does not end it
        QVERIFY(!shouldBeAway(c, {900, false, false, true}));  // already away by hand in TeamSpeak: DOA keeps out
        c.autoAway = false;
        QVERIFY(!shouldBeAway(c, {900, false, false, false}));
        QVERIFY(shouldBeAway(c, {0, true, false, false}));  // lock still counts
        c.onLock = false;
        QVERIFY(!shouldBeAway(c, {0, true, false, false}));
    }

    void awayRestoresOnlyOwnChanges()
    {
        AwayConfig c;
        c.muteMic = true;
        c.muteSpeakers = true;
        c.moveToAfk = true;
        c.returnToChannel = true;
        // mic already muted by hand; speakers on; in channel 7; AFK channel 9
        const SelfState before{false, QString(), true, false, 7};
        AwayChanges made = planAway(c, before, 9);
        made.message = "x";  // the away message DOA wrote
        QVERIFY(made.away);
        QVERIFY(made.mic);  // Away holds the microphone; the arbiter knows a mute by hand is not DOA's to undo
        QVERIFY(made.speakers);
        QVERIFY(made.moved);
        QCOMPARE(made.fromChannel, uint64(7));
        // meanwhile the speakers were turned on by hand; still in the AFK channel
        const RestorePlan back = restoreFor(made, {true, "x", true, false, 9}, 9, true);
        QVERIFY(back.unaway);
        QVERIFY(!back.unmuteSpeakers);  // already on again
        QCOMPARE(back.returnTo, uint64(7));
        // left the AFK channel by hand: no return
        QCOMPARE(restoreFor(made, {true, "x", true, true, 11}, 9, true).returnTo, uint64(0));
        // no AFK channel set: no move
        QVERIFY(!planAway(c, before, 0).moved);
        // already in the AFK channel: no move
        QVERIFY(!planAway(c, {false, QString(), false, false, 9}, 9).moved);
    }

    void awayMessageWrittenByHandIsKept()
    {
        AwayConfig c;
        AwayChanges made = planAway(c, {false, QString(), false, false, 7}, 0);
        made.message = "Away since 14:05";
        // untouched (spaces aside): DOA's own message, updated each minute and cleared when I come back
        QVERIFY(!awayMessageTaken(made, "Away since 14:05 "));
        QVERIFY(restoreFor(made, {true, "Away since 14:05", false, false, 7}, 0, true).unaway);
        // the user wrote their own: DOA stops updating it and leaves it (and the away status) when I come back
        QVERIFY(awayMessageTaken(made, "At dinner, back at 20:00"));
        QVERIFY(!restoreFor(made, {true, "At dinner, back at 20:00", false, false, 7}, 0, true).unaway);
        // DOA did not set the away status: never its message
        made.away = false;
        QVERIFY(!awayMessageTaken(made, "anything"));
    }

    void awayPeriodStartsWhenAwayAnywhere()
    {
        // "Answer each person only once while I am away" starts over with every away period, also TeamSpeak's own away
        AwayPeriods p;
        QVERIFY(p.update(1, true));    // away on tab 1: a new period
        QVERIFY(!p.update(2, true));   // away on tab 2 as well: the same period
        QVERIFY(!p.update(1, false));
        QVERIFY(!p.update(1, true));   // tab 2 stayed away: still the same period
        QVERIFY(!p.update(1, false));
        QVERIFY(!p.update(2, false));  // back everywhere
        QVERIFY(p.update(2, true));    // away again: a new period
        p.forget(2);                   // that tab disconnected
        QVERIFY(p.update(1, true));
    }

    void awayPeriodKnowsWhereAndSinceWhen()
    {
        // an auto reply says since when I am away on that server, also by TeamSpeak's own away
        const AwayPeriods::Start noon{QDateTime(QDate(2026, 11, 24), QTime(12, 0)), 1000}, later{QDateTime(QDate(2026, 11, 24), QTime(13, 0)), 3601000};
        AwayPeriods p;
        QVERIFY(!p.since(1) && !p.anywhere());
        p.update(1, true, noon);
        p.update(1, true, later);  // still away: the start stays
        QCOMPARE(p.since(1)->time, noon.time);
        QCOMPARE(p.since(1)->mono, noon.mono);
        p.restart(1, later);  // DOA knows better (it put its away back after a reconnect)
        QCOMPARE(p.since(1)->time, later.time);
        QVERIFY(!p.since(2));  // online there
        // DOA's away while TeamSpeak's own is on somewhere: the same period (each person still gets one answer)
        QVERIFY(p.anywhere());
        p.update(1, false);
        QVERIFY(!p.since(1) && !p.anywhere());
    }

    void awayTakenOverByHand()
    {
        AwayChanges made;
        made.away = true;
        made.message = "gone";
        QVERIFY(!awayTaken(made, {true, "gone", false, false, 7}));
        QVERIFY(awayTaken(made, {true, "At dinner", false, false, 7}));
        QVERIFY(awayTaken(made, {false, "", false, false, 7}));  // switched off in TeamSpeak
        made.away = false;                                       // away before DOA: never DOA's
        QVERIFY(!awayTaken(made, {false, "", false, false, 7}));
    }

    void anotherServerOnTheTabKeepsDoasChangesDoas()
    {
        AwayConfig c;
        c.muteSpeakers = true;
        AwayChanges made = planAway(c, {false, "", false, false, 7}, 0);
        made.message = "gone";
        // TeamSpeak kept the away status and the speaker mute on the tab
        const SelfState kept{true, "gone", true, true, 3};
        QVERIFY(!planAway(c, kept, 0).away && !planAway(c, kept, 0).speakers);  // looks like the user's own
        AwayChanges now = carryOver(made, planAway(c, kept, 0), kept);
        QVERIFY(now.away && now.speakers);
        QCOMPARE(now.fromChannel, uint64(3));
        // it did not keep them: planned anew; muted by hand before DOA: never DOA's
        now = carryOver(made, planAway(c, {false, "", false, false, 3}, 0), {false, "", false, false, 3});
        QVERIFY(now.away && now.speakers);
        now = carryOver(AwayChanges{}, planAway(c, kept, 0), kept);
        QVERIFY(!now.away && !now.speakers);
        // the user's own message on the tab stays theirs
        const SelfState own{true, "At dinner", false, true, 3};
        QVERIFY(!carryOver(made, planAway(c, own, 0), own).away);
    }

    void fillAwayMessagePlaceholders()
    {
        const QDateTime since(QDate(2026, 11, 24), QTime(14, 5));
        QCOMPARE(fillAwayMessage("Away since {time} ({duration})", since, 65 * 60), QString("Away since 14:05 (1h 05m)"));
        QCOMPARE(fillAwayMessage("{duration}", since, 7 * 60), QString("7m"));
        QCOMPARE(fillAwayMessage("plain", since, 0), QString("plain"));
    }

    void lockDoesNothingUntilEnabled()
    {
        const AwayConfig defaults;
        QVERIFY(!defaults.onLock);
        QVERIFY(!shouldBeAway(defaults, {0, true, false, false}));
    }

    void effectiveIdleCountsTalking()
    {
        // 20 minutes without keyboard/mouse, but I spoke 30 s ago (voice activation): not idle
        QCOMPARE(effectiveIdleSecs(1200, 970000, 1000000), 30);
        QCOMPARE(effectiveIdleSecs(1200, 0, 1000000), 1200);  // never talked
        QCOMPARE(effectiveIdleSecs(10, 0, 1000000), 10);
    }

    void micArbiterReleaseAllGivesBackOnlyItsOwnMute()
    {
        // the plugin stops (unload, disable): a mute DOA made is given back, a mute by hand stays
        bool muted = false;
        MicArbiter m([&] { return muted; }, [&](bool on) { muted = on; });
        m.acquire("away");
        m.acquire("recording");
        QVERIFY(muted);
        m.releaseAll();
        QVERIFY(!muted);
        QVERIFY(!m.holds("away") && !m.holds("recording"));
        muted = true;  // by hand
        m.acquire("away");
        m.releaseAll();
        QVERIFY(muted);
    }

    void micArbiterMutesALiveMicForANewOwner()
    {
        // muted by hand, away takes it (not ours), I unmute to talk, then a recording starts: the live mic is muted
        bool muted = true;
        MicArbiter m([&] { return muted; }, [&](bool on) { muted = on; });
        m.acquire("away");
        muted = false;
        m.acquire("recording");
        QVERIFY(muted);
        m.release("recording");
        m.release("away");
        QVERIFY(!muted);  // DOA muted it: DOA gives it back
    }

    void micArbiterWaitsUntilTheMuteShows()
    {
        // TeamSpeak may show a mute a moment after it was made: a live microphone before that is no manual unmute
        bool muted = false, asked = false;
        MicArbiter m([&] { return muted; }, [&](bool on) { asked = on; });
        m.acquire("away");
        QVERIFY(asked);
        m.sync();
        QVERIFY(m.holds("away"));
        muted = true;  // now it shows
        m.sync();
        QVERIFY(m.holds("away"));
        muted = false;  // the user clicked unmute
        m.sync();
        QVERIFY(!m.holds("away"));
    }

    void micArbiterSharesOneMute()
    {
        bool muted = false;
        MicArbiter m([&] { return muted; }, [&](bool on) { muted = on; });
        // A: away mutes, a recorder comes, I come back: still muted until the recording ends
        m.acquire("away");
        QVERIFY(muted);
        m.acquire("recording");
        m.release("away");
        QVERIFY(muted);
        m.release("recording");
        QVERIFY(!muted);
        // B: recording mutes, I go away, the recording ends: still muted while away
        m.acquire("recording");
        m.acquire("away");
        m.release("recording");
        QVERIFY(muted);
        m.release("away");
        QVERIFY(!muted);
        // muted by hand before: DOA never unmutes it
        muted = true;
        m.acquire("away");
        m.release("away");
        QVERIFY(muted);
        // unmuted by hand while DOA holds it: DOA lets go (no fight)
        muted = false;
        m.acquire("recording");
        QVERIFY(muted);
        muted = false;  // the user clicked unmute
        m.sync();
        QVERIFY(!m.holds("recording"));
        m.release("recording");
        QVERIFY(!muted);
        // a reconnect lost DOA's mute while away: reapply() mutes again (not a manual unmute)
        m.acquire("away");
        muted = false;  // the connection was re-established unmuted
        m.reapply();
        QVERIFY(muted);
        QVERIFY(m.holds("away"));
        m.release("away");
        QVERIFY(!muted);
    }

    void autoReplyRateLimitsAndSkipsSelf()
    {
        AutoReplyConfig c;
        c.enabled = true;
        c.privateMsgs = true;
        c.pokes = false;
        c.onlyWhileAway = true;
        c.awayText = "away";
        c.normalText = "busy";
        AutoReplyGate gate;
        const auto in = [](bool poke) { return AutoReplyInput{poke, false, false, false, false}; };
        QCOMPARE(autoReplyText(c, true, in(false)), QString("away"));
        QCOMPARE(autoReplyText(c, false, in(false)), QString());  // not away, "only while away"
        QCOMPARE(autoReplyText(c, true, in(true)), QString());    // pokes off
        QCOMPARE(autoReplyText(c, true, {false, true, false, false, false}), QString());  // from one of my own tabs
        QCOMPARE(autoReplyText(c, true, {false, false, true, false, false}), QString());  // a ServerQuery client
        QCOMPARE(autoReplyText(c, true, {false, false, false, true, false}), QString());  // blocked by the Spam Blocker
        QCOMPARE(autoReplyText(c, true, {false, false, false, false, true}), QString());  // trusted (exempt by default)
        c.onlyWhileAway = false;
        QCOMPARE(autoReplyText(c, false, in(false)), QString("busy"));

        // two DOA users answering each other: once per 30 s per sender
        QVERIFY(gate.allow("U1=", 0, false));
        QVERIFY(!gate.allow("U1=", 29000, false));
        QVERIFY(gate.allow("U2=", 29000, false));
        QVERIFY(gate.allow("U1=", 30000, false));
        // "once per person while away"
        QVERIFY(gate.allow("U3=", 0, true));
        QVERIFY(!gate.allow("U3=", 120000, true));
        gate.newAwayPeriod();
        QVERIFY(gate.allow("U3=", 240000, true));
    }
};
DOA_TEST(AwayTests)
#include "test_away.moc"
