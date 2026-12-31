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

#include "core/move_tracker.h"
#include "logic/away/auto_reply.h"
#include "logic/away/away_logic.h"
#include "logic/backup/backup_queue.h"
#include "logic/friends/friend_list.h"
#include "logic/mono_clock.h"
#include "logic/protection/rate_limiter.h"
#include "logic/protection/spam_filter.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QThread>
#include <QtTest>

using namespace doa;

// Durations, intervals and rate limits run on the monotonic clock. The logic also copes with a time that
// went back (a caller still on the wall clock, the PC's time set back): that must never block for the jump's length.
class ClockTests : public QObject {
    Q_OBJECT
    static constexpr qint64 kHour = 3600 * 1000;

  private slots:
    void monoClockIsMonotonicAndNotTheWallClock()
    {
        const qint64 a = monoMs();
        QVERIFY(a > 365 * 24 * kHour);  // 0 means "never" to the callers: now - 0 exceeds any window, even after boot
        QThread::msleep(30);
        const qint64 b = monoMs();
        QVERIFY(b - a >= 20);
        QVERIFY(b - a < 5000);
        QVERIFY(monoMs() >= b);
        // not a date: far from the Unix epoch milliseconds
        QVERIFY(qAbs(QDateTime::currentMSecsSinceEpoch() - b) > 24 * kHour);
    }

    void rateLimiterAllowsAfterTheClockWentBack()
    {
        RateLimiter r(10000);
        QVERIFY(r.allow("a", 2 * kHour));
        QVERIFY(!r.allow("a", 2 * kHour + 5000));
        QVERIFY(r.allow("a", kHour));           // clock set back an hour: not "blocked for an hour"
        QVERIFY(!r.allow("a", kHour + 5000));   // the window counts from the new time
        QVERIFY(r.allow("a", kHour + 10000));
    }

    void repeatCounterForgetsHitsFromTheFuture()
    {
        RepeatCounter c(2, 60000);
        QVERIFY(!c.hit("u", 2 * kHour));
        QVERIFY(!c.hit("u", 2 * kHour + 1000));
        // clock set back: the two hits "in the future" must not count, or the third join escalates at once
        QVERIFY(!c.hit("u", kHour));
        QVERIFY(!c.hit("u", kHour + 1000));
        QVERIFY(c.hit("u", kHour + 2000));
    }

    void autoReplyGateAfterTheClockWentBack()
    {
        AutoReplyGate g;
        QVERIFY(g.allow("U1=", 2 * kHour, false));
        QVERIFY(!g.allow("U1=", 2 * kHour + 1000, false));
        QVERIFY(g.allow("U1=", kHour, false));
        QVERIFY(!g.allow("U1=", kHour + 29000, false));
        // "once per away period" is not a time window: a clock change does not reopen it
        QVERIFY(g.allow("U2=", 2 * kHour, true));
        QVERIFY(!g.allow("U2=", kHour, true));
    }

    void friendNotifyAfterTheClockWentBack()
    {
        QHash<QString, qint64> last;
        QVERIFY(shouldNotify("U1=", 2 * kHour, last));
        QVERIFY(shouldNotify("U1=", kHour, last));
        QVERIFY(!shouldNotify("U1=", kHour + 30000, last));
    }

    void idleTimeAfterTheClockWentBack()
    {
        // I last spoke "in the future": the talk time is unknown, so keyboard/mouse idle time decides (Auto Away
        // must not stay off for the length of the jump)
        QCOMPARE(effectiveIdleSecs(1200, 2 * kHour, kHour), 1200);
        QCOMPARE(effectiveIdleSecs(1200, kHour - 30000, kHour), 30);
    }

    void awayDurationComesFromTheElapsedTime()
    {
        // {time} is the wall-clock moment, {duration} the elapsed time (monotonic): a clock change moves neither
        const QDateTime since(QDate(2026, 11, 24), QTime(14, 5));
        QCOMPARE(fillAwayMessage("Away since {time} ({duration})", since, 65 * 60), QString("Away since 14:05 (1h 05m)"));
        QCOMPARE(fillAwayMessage("{duration}", since, -60), QString("0m"));
        QCOMPARE(fillAwayMessage("{duration}", since, 59), QString("0m"));
    }

    void awayMessageFillsInOnePass()
    {
        // the auto reply's {nickname} is filled in the same pass: a nickname "{time}" stays as written
        const QDateTime since(QDate(2026, 11, 24), QTime(14, 5));
        QCOMPARE(fillAwayMessage("Hi {nickname}, away since {time}", since, 0, {{"nickname", "{time}"}}), QString("Hi {time}, away since 14:05"));
        QCOMPARE(fillAwayMessage("{unknown} {time}", since, 0), QString("{unknown} 14:05"));
    }

    void spamHistoryAfterTheClockWentBack()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        f.setRules(c);
        for (int i = 0; i < 5; ++i)
            QVERIFY(!f.check(1, MsgType::Channel, "U", QString("m%1").arg(i), 2 * kHour + i * 100).has_value());
        // clock set back: the five messages "in the future" are not recent ones
        QVERIFY(!f.check(1, MsgType::Channel, "U", "later", kHour).has_value());
        QVERIFY(!f.check(1, MsgType::Channel, "U", "m0", kHour + 100).has_value());  // nor duplicates
    }

    void backupQueueRateAfterTheClockWentBack()
    {
        BackupQueue q(1);
        q.enqueue(1);
        q.enqueue(2);
        QCOMPARE(q.next(2 * kHour).value_or(0), uint64(1));
        QVERIFY(!q.next(2 * kHour + 10).has_value());
        QCOMPARE(q.next(kHour).value_or(0), uint64(2));  // not "one per second" for an hour
    }

    void moveTrackerAfterTheClockWentBack()
    {
        MoveTracker t;
        t.note(1, 7, 30, 2 * kHour);
        QVERIFY(!t.recent(1, 7, 30, 5000, kHour));  // a move "in the future" is not a recent one
    }

    void callersDefaultToTheMonotonicClock()
    {
        MoveTracker t;
        t.note(1, 7, 30);  // default: now on the monotonic clock
        QVERIFY(t.recent(1, 7, 30));
        QVERIFY(t.recent(1, 7, 30, 5000, monoMs()));
    }
};
DOA_TEST(ClockTests)
#include "test_clock.moc"
