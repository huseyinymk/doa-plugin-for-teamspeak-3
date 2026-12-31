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
#include "logic/history/history_store.h"
#include "logic/json_fields.h"
#include "logic/protection/configs.h"

#include <QJsonArray>
#include <QtTest>

using namespace doa;

// Values read back from DOA's files: times and numbers a hand-edited or restored file may hold.
class StoredValueTests : public QObject {
    Q_OBJECT
    const QDateTime local_{QDate(2026, 11, 24), QTime(10, 0, 0, 250)};  // local time, with milliseconds

  private slots:
    void timesAreWrittenInUtcAndReadAsLocalTime()
    {
        const QString s = timeToJson(local_);
        QVERIFY2(s.endsWith(QLatin1Char('Z')), qPrintable(s));  // an instant, not a wall-clock reading
        QCOMPARE(s, local_.toUTC().toString(Qt::ISODateWithMs));
        const QDateTime back = timeFromJson(s);
        QCOMPARE(back.toMSecsSinceEpoch(), local_.toMSecsSinceEpoch());  // the same moment, milliseconds kept
        QCOMPARE(back.timeSpec(), Qt::LocalTime);                        // shown in local time
        QCOMPARE(back.toString("yyyy-MM-dd HH:mm:ss.zzz"), QString("2026-11-24 10:00:00.250"));
        QVERIFY(timeToJson(QDateTime()).isEmpty());
        QVERIFY(!timeFromJson(QString()).isValid());
        QVERIFY(!timeFromJson(QStringLiteral("garbage")).isValid());
    }

    void timesWrittenBeforeUtcAreLocalTime()
    {
        // older files: local time without an offset
        const QDateTime old = timeFromJson(QStringLiteral("2026-11-24T10:00:00"));
        QCOMPARE(old, QDateTime(QDate(2026, 11, 24), QTime(10, 0), Qt::LocalTime));
        QCOMPARE(old.toString("HH:mm"), QString("10:00"));
        // a time with an offset is that moment, shown in local time
        const QDateTime utc = timeFromJson(QStringLiteral("2026-11-24T07:00:00Z"));
        QCOMPARE(utc.toMSecsSinceEpoch(), QDateTime(QDate(2026, 11, 24), QTime(7, 0), Qt::UTC).toMSecsSinceEpoch());
        QCOMPARE(utc.timeSpec(), Qt::LocalTime);
    }

    void snapshotTimesInUtc()
    {
        ChannelSnapshot s;
        s.id = 5;
        s.taken = local_;
        s.deletedAt = local_.addSecs(3600);
        const QJsonObject o = s.toJson();
        QVERIFY(o.value("taken").toString().endsWith(QLatin1Char('Z')));
        QVERIFY(o.value("deletedAt").toString().endsWith(QLatin1Char('Z')));
        const ChannelSnapshot b = ChannelSnapshot::fromJson(o);
        QCOMPARE(b.taken.toMSecsSinceEpoch(), s.taken.toMSecsSinceEpoch());
        QCOMPARE(b.deletedAt.toMSecsSinceEpoch(), s.deletedAt.toMSecsSinceEpoch());  // also names the copy (id@ms)
        QCOMPARE(b.deletedAt.toString("HH:mm"), QString("11:00"));
        // an older copy
        const ChannelSnapshot old = ChannelSnapshot::fromJson({{"id", "5"}, {"taken", "2026-11-24T10:00:00"}, {"deletedAt", "2026-11-24T11:30:00"}});
        QCOMPARE(old.deletedAt, QDateTime(QDate(2026, 11, 24), QTime(11, 30), Qt::LocalTime));
    }

    void historyTimesInUtc()
    {
        HistoryStore s;
        HistoryEntry e;
        e.key = "UID1";
        e.last = local_;
        s.recordConnect(e);
        const QJsonArray a = s.toJson();
        QVERIFY(a.at(0).toObject().value("last").toString().endsWith(QLatin1Char('Z')));
        QVERIFY(a.at(0).toObject().value("first").toString().endsWith(QLatin1Char('Z')));
        const HistoryEntry b = HistoryStore::fromJson(a).entries().first();
        QCOMPARE(b.last.toMSecsSinceEpoch(), local_.toMSecsSinceEpoch());
        QCOMPARE(b.last.toString("HH:mm"), QString("10:00"));
        const HistoryEntry old = HistoryStore::fromJson({QJsonObject{{"key", "UID1"}, {"first", "2026-01-02T03:04:05"}, {"last", "2026-11-24T10:00:00"}}})
                                     .entries()
                                     .first();
        QCOMPARE(old.first, QDateTime(QDate(2026, 1, 2), QTime(3, 4, 5), Qt::LocalTime));
        QCOMPARE(old.last, QDateTime(QDate(2026, 11, 24), QTime(10, 0), Qt::LocalTime));
    }

    void idsFromJson()
    {
        QCOMPARE(jsonId(QJsonValue(42.0)), uint64(42));
        QCOMPARE(jsonId(QJsonValue("18446744073709551615")), uint64(18446744073709551615ULL));  // a string keeps 64 bits
        QCOMPARE(jsonId(QJsonValue(-5.0)), uint64(0));  // never a huge id from a negative number
        QCOMPARE(jsonId(QJsonValue("-5")), uint64(0));
        QCOMPARE(jsonId(QJsonValue(1.5)), uint64(0));
        QCOMPARE(jsonId(QJsonValue(1e30)), uint64(0));
        QCOMPARE(jsonId(QJsonValue("x")), uint64(0));
        QCOMPARE(jsonId(QJsonValue(true)), uint64(0));
        QCOMPARE(jsonId(QJsonValue()), uint64(0));
    }

    void snapshotIdsAndPermissionsValidated()
    {
        const ChannelSnapshot s = ChannelSnapshot::fromJson(
            {{"id", -3.0}, {"parent", "-1"}, {"order", 7.0}, {"perms", QJsonArray{QJsonArray{-1.0, 5, false, false}, QJsonArray{142.0, 10, false, false}}}});
        QCOMPARE(s.id, uint64(0));
        QCOMPARE(s.parent, uint64(0));
        QCOMPARE(s.order, uint64(7));
        QCOMPARE(s.perms.size(), 1);  // a negative permission id is dropped
        QCOMPARE(s.perms.first().id, 142u);
    }

    void guardRuleValuesClamped()
    {
        const GuardRule r = GuardRule::fromJson({{"targetChannel", -4.0}, {"escalateCount", 0}, {"escalateMinutes", -2}});
        QCOMPARE(r.targetChannel, uint64(0));
        QVERIFY(r.escalateCount >= 1);
        QVERIFY(r.escalateMinutes >= 1);
        const GuardRule big = GuardRule::fromJson({{"escalateCount", 100000}, {"escalateMinutes", 999999}});
        QCOMPARE(big.escalateCount, 50);      // the settings page's limits
        QCOMPARE(big.escalateMinutes, 1440);
        QCOMPARE(GuardRule::fromJson({{"targetChannel", "12"}}).targetChannel, uint64(12));
    }

    void remapSkipsNegativeIds()
    {
        const QJsonArray out = remapIdArray(QJsonArray{-1.0, 5.0}, {{5, 50}, {0, 99}});
        QCOMPARE(out.at(0).toDouble(), -1.0);  // left as it was, never mapped
        QCOMPARE(out.at(1).toDouble(), 50.0);
    }

    void historyNumbersValidated()
    {
        const HistoryEntry e = HistoryStore::fromJson({QJsonObject{{"key", "k"}, {"typedPort", 70000}, {"resolvedPort", -1}, {"count", -3}}})
                                   .entries()
                                   .first();
        QCOMPARE(e.typedPort, quint16(9987));  // out of range: the default port, not 70000 % 65536
        QCOMPARE(e.resolvedPort, quint16(0));
        QCOMPARE(e.count, 1);
    }
};
DOA_TEST(StoredValueTests)
#include "test_stored_values.moc"
