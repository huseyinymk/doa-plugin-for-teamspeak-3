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
#include "logic/protection/anti_move_logic.h"
#include "logic/protection/configs.h"
#include "logic/protection/guard_decision.h"
#include "logic/protection/my_connections.h"
#include "logic/protection/notifier_logic.h"
#include "logic/protection/placeholders.h"
#include "logic/protection/rate_limiter.h"
#include "logic/protection/scope.h"
#include "logic/protection/spam_filter.h"

#include <QJsonArray>
#include <QtTest>

using namespace doa;

class ProtectionTests : public QObject {
    Q_OBJECT
  private slots:
    void scopeAllAppliesEverywhere()
    {
        ServerScope s;
        QVERIFY(s.appliesTo("A"));
        QVERIFY(s.appliesTo("B"));
    }

    void scopeOnlySelected()
    {
        ServerScope s;
        s.all = false;
        s.servers = QStringList{"A"};
        QVERIFY(s.appliesTo("A"));
        QVERIFY(!s.appliesTo("B"));
        QCOMPARE(ServerScope::fromJson(s.toJson()).servers, QStringList{"A"});
        QVERIFY(!ServerScope::fromJson(s.toJson()).all);
    }

    void placeholdersFilled()
    {
        QCOMPARE(fillPlaceholders("{nickname} in {channel} {x}", {{"nickname", "Ali"}, {"channel", "Room"}}), QString("Ali in Room {x}"));
        // a value is never filled again: a nickname "{channel}" or "{me}" stays as written
        QCOMPARE(fillPlaceholders("{a} {b}", {{"a", "{b}"}, {"b", "X"}}), QString("{b} X"));
        QCOMPARE(fillPlaceholders("Hi {nickname}, I am {me}", {{"nickname", "{me}"}, {"me", "Owner"}}), QString("Hi {me}, I am Owner"));
    }

    void rateLimiterBlocksWithinWindow()
    {
        RateLimiter r(10000);
        QVERIFY(r.allow("a", 0));
        QVERIFY(!r.allow("a", 5000));
        QVERIFY(r.allow("b", 5000));
        QVERIFY(r.allow("a", 10001));
    }

    void repeatCounterEscalatesAfterMax()
    {
        RepeatCounter c(3, 300000);
        QVERIFY(!c.hit("u", 0));
        QVERIFY(!c.hit("u", 1000));
        QVERIFY(!c.hit("u", 2000));
        QVERIFY(c.hit("u", 3000));
        c.reset("u");
        QVERIFY(!c.hit("u", 4000));
        RepeatCounter d(1, 1000);
        QVERIFY(!d.hit("u", 0));
        QVERIFY(!d.hit("u", 5000));  // first hit fell out of the window
    }

    void configsRoundTripAndDefaults()
    {
        AntiMoveConfig a;
        a.enabled = true;
        a.returnOnChannelKick = true;
        a.notifyMover.text = "x";
        QCOMPARE(AntiMoveConfig::fromJson(a.toJson()).toJson(), a.toJson());
        QCOMPARE(AntiMoveConfig::fromJson({}).toJson(), AntiMoveConfig{}.toJson());
        QCOMPARE(AntiMoveConfig::fromJson({}).notifyMover.text, QString("Please do not move me."));

        StayAwayConfig s;
        s.rule.action = GuardAction::KickChannel;
        s.rule.escalate = true;
        QCOMPARE(StayAwayConfig::fromJson(s.toJson()).toJson(), s.toJson());
        QCOMPARE(StayAwayConfig::fromJson({}).toJson(), StayAwayConfig{}.toJson());

        GuardRule g;
        g.action = GuardAction::MoveTo;
        g.targetChannel = 42;
        QCOMPARE(GuardRule::fromJson(g.toJson()).targetChannel, uint64(42));

        SpamConfig sp;
        sp.pokes.blockedWords = QStringList{"spam"};
        sp.autoReply.enabled = true;
        QCOMPARE(SpamConfig::fromJson(sp.toJson()).toJson(), sp.toJson());
        QCOMPARE(SpamConfig::fromJson({}).toJson(), SpamConfig{}.toJson());
        QCOMPARE(SpamConfig::fromJson({}).pokes.maxLength, 300);

        NotifierRule n;
        n.windows = true;
        n.messageJoiner.enabled = true;
        QCOMPARE(NotifierRule::fromJson(n.toJson()).toJson(), n.toJson());
        QJsonObject withExtra = n.toJson();
        withExtra["futureKey"] = 1;
        QCOMPARE(NotifierRule::fromJson(withExtra).toJson(), n.toJson());
    }

    void spamRulesFromFileAreClamped()
    {
        // a hand-edited or restored file with 0 must not turn every message into "flood" or "too long"
        const SpamTypeRules r = SpamTypeRules::fromJson({{"floodCount", 0}, {"floodSeconds", -5}, {"maxLength", 0}, {"duplicateSeconds", -1}});
        QVERIFY(r.floodCount >= 1);
        QVERIFY(r.floodSeconds >= 1);
        QVERIFY(r.maxLength >= 1);
        QVERIFY(r.duplicateSeconds >= 1);
    }

    void spamEmpty()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        f.setRules(c);
        QCOMPARE(f.check(1, MsgType::Poke, "U", "  ", 0).value_or("pass"), QString("empty"));
        QVERIFY(!f.check(1, MsgType::Poke, "U", "hello", 0).has_value());
    }

    void spamTooLongCountsCharacters()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.privateMsgs.blockLong = true;
        c.privateMsgs.maxLength = 300;
        c.privateMsgs.blockDuplicates = false;
        f.setRules(c);
        const QString g = QString::fromUtf8("\xC4\x9F");
        QCOMPARE(f.check(1, MsgType::Private, "U", g.repeated(301), 0).value_or("pass"), QString("too long"));
        QVERIFY(!f.check(1, MsgType::Private, "U", g.repeated(300), 0).has_value());
    }

    void spamDuplicateWithinWindow()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        f.setRules(c);
        QVERIFY(!f.check(1, MsgType::Private, "U", "same", 0).has_value());
        QCOMPARE(f.check(1, MsgType::Private, "U", " same ", 10000).value_or("pass"), QString("duplicate"));
        QVERIFY(!f.check(1, MsgType::Private, "V", "same", 10000).has_value());
        QVERIFY(!f.check(1, MsgType::Private, "U", "same", 41000).has_value());
    }

    void spamFloodCount()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        f.setRules(c);
        for (int i = 0; i < 5; ++i)
            QVERIFY(!f.check(1, MsgType::Channel, "U", QString("m%1").arg(i), i * 100).has_value());
        QCOMPARE(f.check(1, MsgType::Channel, "U", "m6", 600).value_or("pass"), QString("flood"));
    }

    void spamBlockedWordCaseInsensitive()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.serverMsgs.blockedWords = QStringList{"Reklam"};
        f.setRules(c);
        QCOMPARE(f.check(1, MsgType::Server, "U", "bu bir REKLAM", 0).value_or("pass"), QString("blocked word"));
    }

    void spamBlockAll()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.pokes.blockAll = true;
        f.setRules(c);
        QCOMPARE(f.check(1, MsgType::Poke, "U", "hi", 0).value_or("pass"), QString("blocked"));
        QVERIFY(!f.check(1, MsgType::Private, "U", "hi", 0).has_value());
    }

    void spamDisabledPassesEverything()
    {
        SpamFilter f;
        f.setRules(SpamConfig{});
        QVERIFY(!f.check(1, MsgType::Poke, "U", "", 0).has_value());
    }

    void guardIgnoresMeQueryTrustedAndMovedInByMe()
    {
        GuardRule r;
        r.enabled = true;
        QVERIFY(guardDecision(r, false, false, false, false).has_value());
        QVERIFY(!guardDecision(r, true, false, false, false).has_value());
        QVERIFY(!guardDecision(r, false, true, false, false).has_value());
        QVERIFY(!guardDecision(r, false, false, true, false).has_value());
        QVERIFY(!guardDecision(r, false, false, false, true).has_value());
        r.exemptTrusted = false;
        QVERIFY(guardDecision(r, false, false, false, true).has_value());
    }

    void moveTrackerRemembersRecentMoves()
    {
        MoveTracker t;
        t.note(1, 7, 30, 1000);  // tab 1 moved client 7 into channel 30
        QVERIFY(t.recent(1, 7, 30, 5000, 3000));
        QVERIFY(!t.recent(1, 7, 30, 5000, 7000));
        QVERIFY(!t.recent(2, 7, 30, 5000, 3000));
    }

    void moveTrackerOnlyMatchesTheChannelWeMovedTo()
    {
        // We moved client 7 out to channel 1; their own join into guarded channel 8 a second later is not our move.
        MoveTracker t;
        t.note(1, 7, 1, 1000);
        QVERIFY(!t.recent(1, 7, 8, 5000, 2000));
    }

    void spamNoteIncludesTextDefaultsOffAndRoundTrips()
    {
        QVERIFY(!SpamConfig{}.noteIncludesText);
        SpamConfig c;
        c.noteIncludesText = true;
        QVERIFY(SpamConfig::fromJson(c.toJson()).noteIncludesText);
    }

    void notifierSoundFileRoundTrips()
    {
        NotifierRule r;
        QVERIFY(r.soundFile.isEmpty());
        r.soundFile = QStringLiteral("C:/sounds/x.wav");
        QCOMPARE(NotifierRule::fromJson(r.toJson()).soundFile, QStringLiteral("C:/sounds/x.wav"));
    }

    void notifierAppliesHonoursOptions()
    {
        NotifierRule r;
        QVERIFY(notifierApplies(r, false, false, false));
        QVERIFY(!notifierApplies(r, true, false, false));  // me
        r.skipWhenInChannel = true;
        QVERIFY(!notifierApplies(r, false, false, true));
        QVERIFY(notifierApplies(r, false, false, false));
        r.exemptTrusted = true;
        QVERIFY(!notifierApplies(r, false, true, false));
        r.enabled = false;
        QVERIFY(!notifierApplies(r, false, false, false));
    }

    void notifierIgnoresClientsIMoved()
    {
        NotifierRule r;
        QVERIFY(!notifierApplies(r, false, false, false, /*movedByMe*/ true));
        QVERIFY(notifierApplies(r, false, false, false, false));
    }

    // ---- details
    void spamHistoryIsPerTab()
    {
        // The same server message reaches two of my tabs: neither copy is a duplicate of the other.
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        f.setRules(c);
        QVERIFY(!f.check(1, MsgType::Server, "U", "hello all", 0).has_value());
        QVERIFY(!f.check(2, MsgType::Server, "U", "hello all", 10).has_value());
        QCOMPARE(f.check(1, MsgType::Server, "U", "hello all", 20).value_or("pass"), QString("duplicate"));
    }

    void spamBlockedWordTurkishCase()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.privateMsgs.blockedWords = QStringList{QString::fromUtf8("kızıl"), QString::fromUtf8("İzmir"), "Link"};
        f.setRules(c);
        QCOMPARE(f.check(1, MsgType::Private, "A", QString::fromUtf8("KIZIL elma"), 0).value_or("pass"), QString("blocked word"));
        QCOMPARE(f.check(1, MsgType::Private, "B", QString::fromUtf8("izmir'den geldim"), 0).value_or("pass"), QString("blocked word"));
        QCOMPARE(f.check(1, MsgType::Private, "C", QString::fromUtf8("İZMİR"), 0).value_or("pass"), QString("blocked word"));
        QCOMPARE(f.check(1, MsgType::Private, "D", QString::fromUtf8("bir lınk"), 0).value_or("pass"), QString("blocked word"));
        QVERIFY(!f.check(1, MsgType::Private, "E", QString::fromUtf8("merhaba"), 0).has_value());
    }

    void spamLengthCountsCharactersNotUtf16Units()
    {
        SpamFilter f;
        SpamConfig c;
        c.enabled = true;
        c.privateMsgs.blockLong = true;
        c.privateMsgs.maxLength = 3;
        f.setRules(c);
        QVERIFY(!f.check(1, MsgType::Private, "U", QString::fromUtf8("\xF0\x9F\x98\x80\xF0\x9F\x98\x80\xF0\x9F\x98\x80"), 0).has_value());  // 3 emoji
    }

    void configSaveKeepsUnknownKeys()
    {
        // A newer version stored extra keys (top level and nested); saving with this version keeps them.
        QJsonObject stored = AntiMoveConfig{}.toJson();
        stored["futureKey"] = 7;
        QJsonObject scope = stored["scope"].toObject();
        scope["futureNested"] = true;
        stored["scope"] = scope;
        AntiMoveConfig c = AntiMoveConfig::fromJson(stored);
        c.enabled = true;
        c.scope.all = false;
        const QJsonObject saved = keepUnknownKeys(stored, c.toJson());
        QCOMPARE(saved["futureKey"].toInt(), 7);
        QCOMPARE(saved["scope"].toObject()["futureNested"].toBool(), true);
        QCOMPARE(saved["enabled"].toBool(), true);
        QCOMPARE(saved["scope"].toObject()["all"].toBool(), false);
        // arrays are values, not merged
        QJsonObject words{{"blockedWords", QJsonArray{"a", "b"}}};
        QCOMPARE(keepUnknownKeys(words, QJsonObject{{"blockedWords", QJsonArray{"c"}}})["blockedWords"].toArray().size(), 1);
    }

    void stayAwayDoesNotGuardTheDefaultChannel()
    {
        QVERIFY(stayAwayGuards(8, 1));
        QVERIFY(!stayAwayGuards(1, 1));  // everyone arrives in the lobby
        QVERIFY(!stayAwayGuards(0, 1));
    }

    void antiMoveIgnoresOwnMoves()
    {
        AntiMoveConfig c;
        c.enabled = true;
        AntiMoveFacts f;
        f.movedMe = true;
        f.scopeApplies = true;
        QVERIFY(antiMoveShouldReturn(c, f));
        AntiMoveFacts own = f;
        own.moverIsMine = true;  // me, or another of my tabs (e.g. Follow / Return to Last Channel moves)
        QVERIFY(!antiMoveShouldReturn(c, own));
        AntiMoveFacts kicked = f;
        kicked.kicked = true;
        QVERIFY(!antiMoveShouldReturn(c, kicked));
        c.returnOnChannelKick = true;
        QVERIFY(antiMoveShouldReturn(c, kicked));
        AntiMoveFacts trusted = f;
        trusted.moverTrusted = true;
        QVERIFY(!antiMoveShouldReturn(c, trusted));
        c.exemptTrusted = false;
        QVERIFY(antiMoveShouldReturn(c, trusted));
        AntiMoveFacts allowed = f;
        allowed.toAllowedChannel = true;
        QVERIFY(!antiMoveShouldReturn(c, allowed));
        AntiMoveFacts other = f;
        other.scopeApplies = false;
        QVERIFY(!antiMoveShouldReturn(c, other));
        c.enabled = false;
        QVERIFY(!antiMoveShouldReturn(c, f));
    }

    void guardDisabledRuleDoesNothing()
    {
        GuardRule r;
        QVERIFY(!guardDecision(r, false, false, false, false).has_value());
    }

    // Two tabs on server A (sch 2 as client 10 with uid U1, sch 4 as client 11 with uid U2), one tab on server B.
    static MyConnections sampleConnections() { return MyConnections({{4, "A", 11, "U2"}, {2, "A", 10, "U1"}, {3, "B", 10, "U1"}}); }

    void myConnectionsSameServerOnly()
    {
        const MyConnections c = sampleConnections();
        QCOMPARE(c.sameServer(4), (QList<uint64>{2, 4}));
        QCOMPARE(c.sameServer(3), (QList<uint64>{3}));
        QVERIFY(c.sameServer(9).isEmpty());
    }

    void myConnectionsRecognisesMyOtherTabs()
    {
        const MyConnections c = sampleConnections();
        QVERIFY(c.isMyClient(2, 11));   // my other tab on the same server
        QVERIFY(c.isMyClient(2, 10));
        QVERIFY(!c.isMyClient(3, 11));  // client 11 on server B is someone else
        QVERIFY(!c.isMyClient(2, 12));
    }

    void myConnectionsPrimaryIsLowestTab()
    {
        const MyConnections c = sampleConnections();
        QVERIFY(c.isPrimary(2));
        QVERIFY(!c.isPrimary(4));
        QVERIFY(c.isPrimary(3));
    }

    void myConnectionsSameIdentity()
    {
        const MyConnections c({{2, "A", 10, "U1"}, {5, "A", 14, "U1"}});
        QVERIFY(c.isMyIdentity(2, "U1"));
        QVERIFY(!c.isMyIdentity(2, "U9"));
    }
};
DOA_TEST(ProtectionTests)

#include "test_protection.moc"
