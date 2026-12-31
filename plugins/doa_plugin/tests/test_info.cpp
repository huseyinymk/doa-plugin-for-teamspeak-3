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

#include "logic/info/event_ring.h"
#include "logic/info/info_format.h"

#include <QSet>
#include <QtTest>

using namespace doa;

class InfoTests : public QObject {
    Q_OBJECT
  private slots:
    void formatDurationCases()
    {
        QCOMPARE(formatDuration(0), QStringLiteral("0s"));
        QCOMPARE(formatDuration(59), QStringLiteral("59s"));
        QCOMPARE(formatDuration(61), QStringLiteral("1m 1s"));
        QCOMPARE(formatDuration(3600), QStringLiteral("1h 0m"));
        QCOMPARE(formatDuration(90061), QStringLiteral("1d 1h 1m"));
        QCOMPARE(formatDuration(-5), QStringLiteral("0s"));
    }

    void hostWithPortBracketsIpv6()
    {
        QCOMPARE(hostWithPort("2001:db8::1", 9987), QString("[2001:db8::1]:9987"));
        QCOMPARE(hostWithPort("[2001:db8::1]", 9987), QString("[2001:db8::1]:9987"));
        QCOMPARE(hostWithPort("192.0.2.1", 9987), QString("192.0.2.1:9987"));
        QCOMPARE(hostWithPort("ts.example.org", 10011), QString("ts.example.org:10011"));
        QCOMPARE(hostWithPort("fe80::1%1", 9987), QString("[fe80::1%1]:9987"));  // a zone looks like a place for a value
    }

    void renderSkipsDisabledAndEmpty()
    {
        const QList<InfoField> fields{{"a", "Alpha"}, {"b", "Beta"}, {"c", "Gamma"}};
        const QHash<QString, QString> values{{"a", "1"}, {"b", ""}, {"c", "3"}};
        QCOMPARE(renderInfo(fields, values, {"a", "b", "c"}), QStringLiteral("Alpha: 1\nGamma: 3"));
        QCOMPARE(renderInfo(fields, values, {"c"}), QStringLiteral("Gamma: 3"));
        QCOMPARE(renderInfo(fields, values, {}), QString());
    }

    void eventLogRingDropsOldest()
    {
        EventRing r;
        r.setLimit(3);
        QList<quint64> dropped;
        for (int i = 1; i <= 5; ++i) {
            EventRow row;
            row.text = QString::number(i);
            if (const auto d = r.add(row))
                dropped << *d;
        }
        QCOMPARE(r.rows().size(), 3);
        QCOMPARE(r.rows().first().text, QString("3"));
        QCOMPARE(r.rows().last().text, QString("5"));
        QCOMPARE(dropped, (QList<quint64>{1, 2}));  // serials of the dropped rows
        r.setLimit(1);                               // shrinking drops at once
        QCOMPARE(r.rows().size(), 1);
        QCOMPARE(r.rows().first().text, QString("5"));
        r.clear();
        QVERIFY(r.rows().isEmpty());
    }

    void fieldKeysUnique()
    {
        QSet<QString> keys;
        for (const auto& list : {channelFields(), clientFields(), serverFields()})
            for (const InfoField& f : list) {
                QVERIFY2(!keys.contains(f.key), qPrintable(f.key));
                keys.insert(f.key);
                QVERIFY(!f.label.isEmpty());
            }
        QVERIFY(keys.contains("client.uid"));
        QVERIFY(keys.contains("channel.id"));
        QVERIFY(keys.contains("server.uptime"));
    }
};
DOA_TEST(InfoTests)
#include "test_info.moc"
