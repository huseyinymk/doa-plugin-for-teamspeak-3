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

#include "logic/history/address.h"
#include "logic/history/history_store.h"

#include <QtTest>

using namespace doa;

class HistoryTests : public QObject {
    Q_OBJECT
  private slots:
    void tsdnsDomainIsTheRegisteredOne()
    {
        // TeamSpeak's TSDNS readme: "i.will.roxx.your.soxs.myclan.com" is asked of myclan.com's TSDNS server only
        QCOMPARE(tsdnsDomain("i.will.roxx.your.soxs.myclan.com"), QString("myclan.com"));
        QCOMPARE(tsdnsDomain("Voice.Example.com"), QString("example.com"));
        QCOMPARE(tsdnsDomain("example.com"), QString("example.com"));
        // two-part public suffixes belong to nobody's TeamSpeak server
        QCOMPARE(tsdnsDomain("ts.example.co.uk"), QString("example.co.uk"));
        QCOMPARE(tsdnsDomain("example.com.tr"), QString("example.com.tr"));
        QVERIFY(tsdnsDomain("co.uk").isEmpty());
        QVERIFY(tsdnsDomain("localhost").isEmpty());
        QVERIFY(tsdnsDomain("1.2.3.4").isEmpty());
        QVERIFY(tsdnsDomain("2001:db8::1").isEmpty());
    }

    void tsdnsAnswers_data()
    {
        QTest::addColumn<QString>("answer");
        QTest::addColumn<QString>("expected");  // "ip port", "" = not an address
        QTest::newRow("ip and port") << "12.13.14.15:10000" << "12.13.14.15 10000";
        QTest::newRow("typed port") << "12.13.14.15:$PORT" << "12.13.14.15 7777";
        QTest::newRow("no port: the default") << "12.13.14.15" << "12.13.14.15 9987";
        QTest::newRow("line end") << "12.13.14.15:10000\r\n" << "12.13.14.15 10000";
        QTest::newRow("IPv6") << "[2001:db8::1]:9988" << "2001:db8::1 9988";
        QTest::newRow("IPv6 without port") << "[2001:db8::1]" << "2001:db8::1 9987";
        QTest::newRow("several") << "[2001:db8::1]:9987 1.2.3.4:9988 5.6.7.8:9989" << "1.2.3.4 9988";
        QTest::newRow("not found") << "404" << "";
        QTest::newRow("empty") << "" << "";
        QTest::newRow("IPv6 without brackets") << "2001:db8::1" << "";
        QTest::newRow("short address") << "10.1:9987" << "";
        QTest::newRow("number too big") << "1.2.3.400:9987" << "";
        QTest::newRow("bad port") << "1.2.3.4:99999" << "";
        QTest::newRow("cut off") << "1.2.3.4:" << "";
        QTest::newRow("a web server") << "HTTP/1.1 400 Bad Request" << "";
    }
    void tsdnsAnswers()
    {
        QFETCH(QString, answer);
        QFETCH(QString, expected);
        const auto a = parseTsdnsAnswer(answer, 7777);
        QCOMPARE(a ? QStringLiteral("%1 %2").arg(a->ip).arg(a->port) : QString(""), expected);
    }

    void addressParsing()
    {
        auto check = [](const QString& typed, const QString& host, quint16 port, bool ip) {
            const ServerAddress a = parseAddress(typed);
            QCOMPARE(a.host, host);
            QCOMPARE(a.port, port);
            QCOMPARE(a.isIp, ip);
        };
        check("ts.example.com", "ts.example.com", 9987, false);
        check(" TS.Example.com:1234 ", "ts.example.com", 1234, false);
        check("1.2.3.4:9987", "1.2.3.4", 9987, true);
        check("1.2.3.4", "1.2.3.4", 9987, true);
        check("[2001:db8::1]:9988", "2001:db8::1", 9988, true);
        check("2001:db8::1", "2001:db8::1", 9987, true);
        check("host.example:abc", "host.example", 9987, false);
        check("host.example:70000", "host.example", 9987, false);
        check("404", "404", 9987, false);  // a name (QHostAddress would read it as 0.0.1.148)
    }

    void historyMergesByKey()
    {
        HistoryStore s;
        HistoryEntry e;
        e.key = "UID1";
        e.serverName = "Old name";
        e.typedHost = "ts.example.com";
        e.nickname = "Me";
        e.last = QDateTime(QDate(2026, 1, 1), QTime(10, 0));
        s.recordConnect(e);
        e.serverName = "New name";
        e.last = QDateTime(QDate(2026, 2, 1), QTime(12, 0));
        s.recordConnect(e);
        QCOMPARE(s.entries().size(), 1);
        const HistoryEntry got = s.entries().first();
        QCOMPARE(got.count, 2);
        QCOMPARE(got.first, QDateTime(QDate(2026, 1, 1), QTime(10, 0)));
        QCOMPARE(got.last, QDateTime(QDate(2026, 2, 1), QTime(12, 0)));
        QCOMPARE(got.serverName, QString("New name"));
    }

    void historyKeepsResolvedIpAcrossConnects()
    {
        HistoryStore s;
        HistoryEntry e;
        e.key = "UID1";
        e.last = QDateTime::currentDateTime();
        s.recordConnect(e);
        s.setResolved("UID1", e.typedHost, e.typedPort, "10.0.0.5", 9988);
        s.recordConnect(e);
        QCOMPARE(s.entries().first().resolvedIp, QString("10.0.0.5"));
        QCOMPARE(s.entries().first().resolvedPort, quint16(9988));
    }

    void slowLookupOfAnotherAddressIsIgnored()
    {
        // connected as old.example.com, then as new.example.com: the lookup of the first one is done only now
        HistoryStore s;
        HistoryEntry e;
        e.key = "UID1";
        e.typedHost = "old.example.com";
        s.recordConnect(e);
        e.typedHost = "new.example.com";
        s.recordConnect(e);
        s.setResolved("UID1", "new.example.com", 9987, "10.0.0.2", 9987);
        s.setResolved("UID1", "old.example.com", 9987, "10.0.0.1", 9987);
        QCOMPARE(s.entries().first().resolvedIp, QString("10.0.0.2"));
    }

    void historyJsonRoundTrip()
    {
        HistoryStore s;
        HistoryEntry e;
        e.key = "UID1";
        e.serverName = "Server";
        e.typedHost = "ts.example.com";
        e.typedPort = 9988;
        e.nickname = "Me";
        e.last = QDateTime(QDate(2026, 3, 4), QTime(5, 6, 7));
        s.recordConnect(e);
        s.setResolved("UID1", "ts.example.com", 9988, "1.2.3.4", 9988);
        const HistoryStore back = HistoryStore::fromJson(s.toJson());
        QCOMPARE(back.entries().size(), 1);
        const HistoryEntry b = back.entries().first();
        QCOMPARE(b.serverName, QString("Server"));
        QCOMPARE(b.typedPort, quint16(9988));
        QCOMPARE(b.resolvedIp, QString("1.2.3.4"));
        QCOMPARE(b.count, 1);
        QCOMPARE(b.first, e.last);
    }

    void historyKeyFallsBackToAddress()
    {
        QCOMPARE(historyKey("UID1", "ts.example.com", 9987), QString("UID1"));
        QCOMPARE(historyKey("", "ts.example.com", 9987), QString("ts.example.com:9987"));
    }

    void historyRemove()
    {
        HistoryStore s;
        HistoryEntry e;
        e.key = "A";
        s.recordConnect(e);
        e.key = "B";
        s.recordConnect(e);
        s.remove("A");
        QCOMPARE(s.entries().size(), 1);
        QCOMPARE(s.entries().first().key, QString("B"));
    }
};
DOA_TEST(HistoryTests)
#include "test_history.moc"
