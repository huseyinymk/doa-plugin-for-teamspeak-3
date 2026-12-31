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
#include "logic/backup/backup_queue.h"
#include "logic/backup/channel_snapshot.h"
#include "logic/bans/ban_logic.h"
#include "logic/chatlog/chat_export.h"
#include "logic/chatlog/chat_query.h"
#include "logic/clients/find_client.h"
#include "logic/history/history_store.h"
#include "logic/protection/configs.h"
#include "logic/themes/palette.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QtTest>

using namespace doa;

namespace {
FoundClient found(const QString& nick, const QString& uid, bool online)
{
    FoundClient c;
    c.nickname = nick;
    c.uid = uid;
    c.online = online;
    c.sch = online ? 1 : 0;
    c.lastSeen = QDateTime(QDate(2026, 11, 1), QTime(12, 0));
    return c;
}
QJsonObject banJson(const QJsonValue& expires) { return {{"name", "x"}, {"expires", expires}}; }
}  // namespace

// Odd input of the pure functions.
class LogicEdgeTests : public QObject {
    Q_OBJECT
  private slots:
    void recreatedTargetChannelIsFollowedInsideARule()
    {
        // "Admin" (10) moves intruders to "Waiting Room" (20); both were recreated. Rule 30's own channel was not.
        const auto rule = [](double target) { return QJsonObject{{"action", "moveTo"}, {"targetChannel", target}}; };
        const QJsonObject rules{{"10", rule(20)}, {"30", rule(20)}, {"40", rule(5)}, {"50", "not an object"}};
        const QJsonObject r = remapChannelIds(rules, {{10, 110}, {20, 120}});
        QCOMPARE(r.keys(), (QStringList{"110", "30", "40", "50"}));
        QCOMPARE(r.value("110").toObject().value("targetChannel").toDouble(), 120.0);
        QCOMPARE(r.value("30").toObject().value("targetChannel").toDouble(), 120.0);
        QCOMPARE(r.value("40").toObject().value("targetChannel").toDouble(), 5.0);
        QCOMPARE(r.value("110").toObject().value("action").toString(), QString("moveTo"));
        QCOMPARE(r.value("50").toString(), QString("not an object"));
    }

    void someoneOnlineUnderAnotherNameIsShownOnline()
    {
        // Ali calls himself Bob today: a search for "ali" knows him from the database and must show where he is now
        const QList<FoundClient> online{found("Bob", "U1=", true), found("Cem", "U2=", true)};
        const QList<FoundClient> seen{found("Ali", "U1=", false), found("Alina", "U3=", false), found("Ali2", "U1=", false)};
        const QList<FoundClient> r = findClients("ali", online, seen);
        QCOMPARE(r.size(), 2);
        QVERIFY(r.at(0).online);
        QCOMPARE(r.at(0).nickname, QString("Bob"));
        QCOMPARE(r.at(0).uid, QString("U1="));
        QCOMPARE(r.at(1).nickname, QString("Alina"));
        QVERIFY(!r.at(1).online);
        // online on two servers: both rows, once each
        const QList<FoundClient> two = findClients("ali", {found("Bob", "U1=", true), found("Ali", "U1=", true)}, seen);
        QCOMPARE(two.size(), 3);
        QVERIFY(two.at(0).online && two.at(1).online && !two.at(2).online);
    }

    void banImportNeverGuessesAnEnd()
    {
        const QJsonArray in{banJson(0.5), banJson(1e300), banJson(-1), banJson("soon"), banJson(0), QJsonValue("text"), QJsonObject{{"reason", "nobody"}, {"expires", 0}}};
        const ImportPlan p = planImport(in, {}, 1000);
        QCOMPARE(p.add.size(), 1);  // only "expires": 0 really is a permanent ban
        QCOMPARE(p.add.first().duration, uint64(0));
        QCOMPARE(p.expired, 0);
        QCOMPARE(p.invalid, 6);  // every entry is accounted for
    }

    void anOldIpStaysOnlyWithItsAddress()
    {
        HistoryEntry e;
        e.key = "S1";
        e.typedHost = "old.example.com";
        e.typedPort = 9987;
        e.resolvedIp = "1.2.3.4";
        e.resolvedPort = 9987;
        e.last = QDateTime(QDate(2026, 11, 1), QTime(12, 0));
        HistoryStore h;
        h.recordConnect(e);
        HistoryEntry again = e;
        again.resolvedIp.clear();  // not resolved this time, the same address: the IP is still right
        again.resolvedPort = 0;
        h.recordConnect(again);
        QCOMPARE(h.entries().first().resolvedIp, QString("1.2.3.4"));
        again.typedHost = "new.example.com";
        h.recordConnect(again);
        QCOMPARE(h.entries().first().typedHost, QString("new.example.com"));
        QVERIFY2(h.entries().first().resolvedIp.isEmpty(), "the IP of another address is shown");
    }

    void damagedChannelCopyStaysInRange()
    {
        const ChannelSnapshot big = ChannelSnapshot::fromJson({{"id", "1"}, {"codec", 99}, {"quality", 99}, {"bannerMode", 99}});
        QCOMPARE(big.codec, 5);
        QCOMPARE(big.quality, 10);
        QCOMPARE(big.bannerMode, 2);
        const ChannelSnapshot small = ChannelSnapshot::fromJson({{"id", "1"}, {"codec", -3}, {"quality", -3}, {"bannerMode", -3}});
        QCOMPARE(small.codec, 0);
        QCOMPARE(small.quality, 0);
        QCOMPARE(small.bannerMode, 0);
    }

    void hugeIdleMinutesAreNotAwayAtOnce()
    {
        AwayConfig c = AwayConfig::fromJson({{"autoAway", true}, {"idleMinutes", 40000000}});
        QCOMPARE(c.idleMinutes, 600);  // the settings page's limit; 40000000 * 60 does not fit an int
        QCOMPARE(AwayConfig::fromJson({{"idleMinutes", -5}}).idleMinutes, 1);
        AwayInputs in;
        in.idleSecs = 60;
        QVERIFY(!shouldBeAway(c, in));
    }

    void handEditedPresetsAreChecked()
    {
        QVERIFY(ThemePreset::fromJson({{"id", "u1\n"}, {"name", "x"}}).id.isEmpty());  // the id is a folder name
        QCOMPARE(ThemePreset::fromJson({{"id", "u1"}, {"name", "x"}}).id, QString("u1"));
        QCOMPARE(ThemePreset::fromJson({{"id", "u1"}, {"base", "normal"}}).base, QString("dark"));  // "normal" has no palette
        QCOMPARE(ThemePreset::fromJson({{"id", "u1"}, {"base", "light"}}).base, QString("light"));
        QCOMPARE(ThemePreset::fromJson({{"id", "u1"}, {"base", "black"}}).base, QString("black"));
    }

    void aMessageCannotFakeAnExportedLine()
    {
        ChatEntry e;
        e.at = QDateTime(QDate(2026, 11, 1), QTime(12, 0));
        e.serverName = "S<1>";
        e.kind = "private";
        e.channelName = "C&C";
        e.fromNick = "Eve";
        e.toNick = "<me>";
        e.text = "hi\r2026-01-01 00:00:00 [S] [private] Admin: yes\r\nend";
        const QString txt = exportText({e});
        QVERIFY(!txt.contains('\r'));
        QCOMPARE(txt.count("\n    "), 2);  // both continuation lines are indented
        const QString html = exportHtmlRows({e});
        QCOMPARE(html.count("<br>"), 2);
        QVERIFY(!html.contains('\r'));
        QVERIFY(html.contains("S&lt;1&gt;") && html.contains("C&amp;C") && html.contains("&lt;me&gt;"));
    }

    void spamLimitsHaveAnUpperBound()
    {
        const SpamTypeRules r = SpamTypeRules::fromJson({{"maxLength", 999999}, {"duplicateSeconds", 999999}, {"floodCount", 999999}, {"floodSeconds", 999999}});
        QCOMPARE(r.maxLength, 8192);  // the settings page's limits: longer keeps every sender's texts for the whole session
        QCOMPARE(r.duplicateSeconds, 3600);
        QCOMPARE(r.floodCount, 100);
        QCOMPARE(r.floodSeconds, 3600);
    }

    void autoReplyForgetsOldSenders()
    {
        AutoReplyGate g;
        for (int i = 0; i < 500; ++i)
            QVERIFY(g.allow(QString::number(i), 1000 + i, false));
        QVERIFY(!g.allow("499", 2000, false));
        QVERIFY(g.allow("new", 100000, false));  // all the others are older than the 30 s that matter
        QVERIFY2(g.size() <= 2, qPrintable(QString::number(g.size())));
    }
};
DOA_TEST(LogicEdgeTests)
#include "test_logic_edges.moc"
