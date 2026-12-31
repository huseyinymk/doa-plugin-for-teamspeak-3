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

#include "logic/protection/anti_move_brake.h"
#include "logic/protection/auto_pacing.h"
#include "logic/protection/configs.h"
#include "logic/protection/guard_tabs.h"
#include "logic/protection/rate_limiter.h"
#include "logic/punish_logic.h"
#include "logic/text_cut.h"

#include <QtTest>

using namespace doa;

// Details of the protection modules and the mass actions.
class GuardTests : public QObject {
    Q_OBJECT
  private slots:
    // ---- guard action: a stable JSON key, the UI label is only shown
    void guardActionIsStoredByKey()
    {
        GuardRule r;
        r.action = GuardAction::KickChannel;
        QCOMPARE(r.toJson().value("action").toString(), QString("kickChannel"));
        QCOMPARE(GuardRule::fromJson(r.toJson()).action, GuardAction::KickChannel);
        for (GuardAction a : {GuardAction::MoveBack, GuardAction::MoveDefault, GuardAction::MoveTo, GuardAction::KickChannel, GuardAction::MuteLocal,
                              GuardAction::WarnOnly}) {
            GuardRule g;
            g.action = a;
            QCOMPARE(GuardRule::fromJson(g.toJson()).action, a);
            QVERIFY(guardActionKey(a) != guardActionName(a));  // the label may change, the key may not
        }
    }

    void guardActionReadsLabelsOfOlderVersions()
    {
        // older settings have the UI label
        QCOMPARE(GuardRule::fromJson({{"action", "Kick from channel"}}).action, GuardAction::KickChannel);
        QCOMPARE(GuardRule::fromJson({{"action", "Mute locally"}}).action, GuardAction::MuteLocal);
        QCOMPARE(GuardRule::fromJson({{"action", "Move to chosen channel"}}).action, GuardAction::MoveTo);
        QCOMPARE(GuardRule::fromJson({{"action", "Warn only"}}).action, GuardAction::WarnOnly);
        // a rule written that way is stored with the key on the next save
        QCOMPARE(GuardRule::fromJson({{"action", "Warn only"}}).toJson().value("action").toString(), QString("warnOnly"));
    }

    void unknownGuardActionOnlyWarnsAndIsKept()
    {
        // a newer version's action: never the aggressive default, and a save with this version does not destroy it
        GuardRule r = GuardRule::fromJson({{"enabled", true}, {"action", "banForAnHour"}});
        QCOMPARE(r.action, GuardAction::WarnOnly);
        QCOMPARE(r.toJson().value("action").toString(), QString("banForAnHour"));
        QCOMPARE(GuardRule::fromJson(r.toJson()).action, GuardAction::WarnOnly);
        r.action = GuardAction::KickChannel;  // chosen here: that is what is stored
        QCOMPARE(r.toJson().value("action").toString(), QString("kickChannel"));
        QCOMPARE(GuardRule::fromJson({{"action", 7}}).action, GuardAction::WarnOnly);  // not even a text
        QCOMPARE(GuardRule::fromJson(QJsonObject{}).action, GuardAction::MoveBack);    // not stored at all: the default
    }

    // ---- several of my tabs in one guarded channel
    void lowestOfMyTabsEnforces()
    {
        QVERIFY(enforcingTab(2, {4, 2}));
        QVERIFY(!enforcingTab(4, {4, 2}));
        QVERIFY(enforcingTab(3, {3}));
        QVERIFY(!enforcingTab(3, {}));
    }

    void otherTabsOnlyMuteLocally()
    {
        // a local mute is per connection: every tab mutes; moves, kicks and messages come from one tab only
        QVERIFY(guardActsHere(GuardAction::MuteLocal, false));
        QVERIFY(guardActsHere(GuardAction::MuteLocal, true));
        for (GuardAction a : {GuardAction::MoveBack, GuardAction::MoveDefault, GuardAction::MoveTo, GuardAction::KickChannel, GuardAction::WarnOnly}) {
            QVERIFY(!guardActsHere(a, false));
            QVERIFY(guardActsHere(a, true));
        }
    }

    // ---- Anti Move loop brake
    void antiMoveBrakePausesAfterThreeReturnsIn30s()
    {
        AntiMoveBrake b;
        QCOMPARE(b.onReturn("tab1", 0), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("tab1", 5000), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("tab1", 10000), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("tab1", 15000), AntiMoveBrake::PausedNow);  // the 4th within 30 s: another mover fights back
        QCOMPARE(b.onReturn("tab1", 16000), AntiMoveBrake::Paused);
        QCOMPARE(b.onReturn("tab2", 16000), AntiMoveBrake::Return);     // per tab
        QCOMPARE(b.onReturn("tab1", 15000 + 119000), AntiMoveBrake::Paused);
        QCOMPARE(b.onReturn("tab1", 15000 + 120000), AntiMoveBrake::Return);  // 2 minutes later it works again
    }

    void antiMoveBrakeForgetsOldReturns()
    {
        AntiMoveBrake b;
        QCOMPARE(b.onReturn("t", 0), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("t", 10000), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("t", 20000), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("t", 31000), AntiMoveBrake::Return);  // the first one is older than 30 s
        b.reset("t");
        QCOMPARE(b.onReturn("t", 32000), AntiMoveBrake::Return);
    }

    void antiMoveBrakeStaysSmall()
    {
        // one entry for each person who ever came in: they go when they do not count any more
        AntiMoveBrake b(1, 30000, 120000);
        for (int i = 0; i < 50; ++i)
            QCOMPARE(b.onReturn(QStringLiteral("1|%1").arg(i), i), AntiMoveBrake::Return);
        QCOMPARE(b.onReturn("1|0", 100), AntiMoveBrake::PausedNow);
        QCOMPARE(b.onReturn("2|0", 40000), AntiMoveBrake::Return);
        QCOMPARE(b.size(), 2);  // the pause, and the one of now
        b.forget("1|");         // a connection ended
        QCOMPARE(b.size(), 1);
        QCOMPARE(b.onReturn("1|0", 41000), AntiMoveBrake::Return);
    }

    // ---- pacing of automatic protection commands
    void pacingWithoutFloodProtectionIsImmediate()
    {
        AutoPacing p;
        p.setBaseGapMs(0);
        QCOMPARE(p.delayMs(0), qint64(0));
        p.sent(0);
        QCOMPARE(p.delayMs(0), qint64(0));
    }

    void pacingKeepsTheFloodProtectionGap()
    {
        AutoPacing p;
        p.setBaseGapMs(300);
        QCOMPARE(p.delayMs(1000), qint64(0));
        p.sent(1000);
        QCOMPARE(p.delayMs(1100), qint64(200));
        QCOMPARE(p.delayMs(1300), qint64(0));
    }

    void pacingSlowsDownAfterAFloodErrorOncePerBurst()
    {
        AutoPacing p;
        p.setBaseGapMs(0);
        QCOMPARE(p.flooded(0), 1000);
        QCOMPARE(p.flooded(10), 1000);  // the same burst: many answers arrive at once, one step slower only
        QCOMPARE(p.flooded(1500), 2000);
        QCOMPARE(p.flooded(4000), 4000);
        QCOMPARE(p.flooded(9000), 5000);  // capped
        p.sent(9000);
        QCOMPARE(p.delayMs(9000), qint64(5000));
        p.calm(9000 + 59000);
        QCOMPARE(p.gapMs(), 5000);
        p.calm(9000 + 60000);  // a minute without flood errors: back to the configured gap
        QCOMPARE(p.gapMs(), 0);
    }

    void pacingFloodNeverGoesBelowTheBase()
    {
        AutoPacing p;
        p.setBaseGapMs(3000);
        QCOMPARE(p.flooded(0), 5000);
        p.setBaseGapMs(300);  // settings changed: the slow-down stays until calm
        QCOMPARE(p.gapMs(), 5000);
    }

    // ---- limiter maps do not grow forever
    void rateLimiterPrunesExpiredKeys()
    {
        RateLimiter r(1000);
        for (int i = 0; i < 1000; ++i)
            QVERIFY(r.allow(QString::number(i), i));
        QVERIFY(r.size() <= 1000);
        QVERIFY(r.allow("late", 5000));  // everything else expired long ago
        QVERIFY(r.size() < 300);
        QVERIFY(!r.allow("late", 5500));  // a live key still limits
    }

    void repeatCounterPrunesExpiredKeys()
    {
        RepeatCounter c(3, 1000);
        for (int i = 0; i < 1000; ++i)
            QVERIFY(!c.hit(QString::number(i), i));
        QVERIFY(!c.hit("late", 5000));
        QVERIFY(c.size() < 300);
    }

    void repeatCounterKeepsEachKeysOwnWindow()
    {
        // Anti Channel Join: "Admin" escalates after more than 3 joins within 30 min, "Lobby" within 1 min
        constexpr qint64 kMin = 60000;
        RepeatCounter c(3, 30 * kMin);
        const auto admin = [&](qint64 at) {
            c.configure(3, 30 * kMin);
            return c.hit("admin", at);
        };
        QVERIFY(!admin(0));
        QVERIFY(!admin(5 * kMin));
        QVERIFY(!admin(10 * kMin));
        c.configure(3, 1 * kMin);
        QVERIFY(!c.hit("lobby", 12 * kMin));  // must not forget the joins into Admin
        QVERIFY(admin(15 * kMin));
    }

    // ---- Delete All Channels confirmation: a long list is cut
    void namePreviewKeepsCharactersWhole()
    {
        const QString emoji = QString::fromUtf8("\xF0\x9F\x98\x80");  // a surrogate pair
        const QString p = namePreview({QString(38, 'x') + emoji + QString(10, 'y')}, 15);
        for (int i = 0; i < p.size(); ++i)
            QVERIFY2(!p.at(i).isHighSurrogate() || (i + 1 < p.size() && p.at(i + 1).isLowSurrogate()), qPrintable(p));
        QVERIFY(p.endsWith(QChar(0x2026)));
        QVERIFY(namePreview({QString(37, 'x') + emoji + QString(10, 'y')}, 15).contains(emoji));  // fits: kept
    }

    void leftWholeNeverCutsAnEmoji()
    {
        const QString emoji = QString::fromUtf8("\xF0\x9F\x98\x80");
        QCOMPARE(leftWhole("ab" + emoji, 3), QString("ab"));
        QCOMPARE(leftWhole("ab" + emoji, 4), "ab" + emoji);
        QCOMPARE(leftWhole("abc", 10), QString("abc"));
        QCOMPARE(leftWhole("abc", 0), QString());
        QCOMPARE(leftWhole("", 5), QString());
    }

    void deleteAllTextCountsChannels()
    {
        QVERIFY(deleteAllText({"Room"}).startsWith("1 channel and all its sub-channels will be deleted permanently."));
        QVERIFY(deleteAllText({"Room", "Other"}).startsWith("2 channels and all their sub-channels will be deleted permanently."));
        QVERIFY(deleteAllText({"Room", "Other"}).endsWith("Room, Other"));
    }

    void clientCountsHaveASingular()
    {
        QCOMPARE(withCount("Ban %1 Clients", 1), QString("Ban 1 Client"));
        QCOMPARE(withCount("Ban %1 Clients", 2), QString("Ban 2 Clients"));
        QCOMPARE(withCount("%1 clients will be banned from the server (%2 excluded).", 1),
                 QString("1 client will be banned from the server (%2 excluded)."));
        QCOMPARE(withCount("Run", 3), QString("Run"));
    }

    void namePreviewCutsLongLists()
    {
        QStringList names;
        for (int i = 1; i <= 40; ++i)
            names << QString("C%1").arg(i);
        const QString p = namePreview(names, 15);
        QVERIFY(p.startsWith("C1, C2, "));
        QVERIFY(p.contains("C15"));
        QVERIFY(!p.contains("C16"));
        QVERIFY(p.endsWith("and 25 more"));
        QCOMPARE(namePreview({"A", "B"}, 15), QString("A, B"));
        QCOMPARE(namePreview({}, 15), QString());
        // a very long name does not make the dialog wider than the screen
        QVERIFY(namePreview({QString(500, 'x')}, 15).size() < 100);
    }
};
DOA_TEST(GuardTests)

#include "test_guard.moc"
