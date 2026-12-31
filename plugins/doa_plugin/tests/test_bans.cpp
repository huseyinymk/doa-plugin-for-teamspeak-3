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
#include "cpu_time.h"
#include "test_registry.h"

#include "core/recent_clients.h"
#include "logic/bans/ban_logic.h"
#include "logic/text_fold.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QtTest>

using namespace doa;

namespace {
BanEntry ban(const QString& name, const QString& uid, qint64 created, qint64 duration, const QString& ip = QString())
{
    BanEntry b;
    b.name = name;
    b.uid = uid;
    b.ip = ip;
    b.created = static_cast<uint64>(created);
    b.duration = static_cast<uint64>(duration);
    b.reason = QStringLiteral("spam");
    b.invokerName = QStringLiteral("Admin");
    return b;
}
// as the Ban List Manager's search does it
bool banMatches(const BanEntry& b, const QString& filter) { return banSearchText(b).contains(searchFold(filter.trimmed())); }
}  // namespace

class BanTests : public QObject {
    Q_OBJECT
  private slots:
    void banRemainingCases()
    {
        QCOMPARE(banRemaining(ban("a", "", 1000, 0), 5000), QString("permanent"));
        QCOMPARE(banRemaining(ban("a", "", 1000, 3600), 1000), QString("1h 0m"));
        QCOMPARE(banRemaining(ban("a", "", 1000, 60), 2000), QString("expired"));
    }

    void editKeepsRemainingDuration()
    {
        BanEntry b;
        b.created = 1000;
        b.duration = 30 * 86400;  // 30 days, created 29 days ago
        QCOMPARE(remainingDuration(b, qint64(1000 + 29 * 86400)), uint64(86400));
        b.duration = 0;  // permanent stays permanent
        QCOMPARE(remainingDuration(b, qint64(5000)), uint64(0));
        b.duration = 60;  // already expired: one minute, never "permanent"
        QCOMPARE(remainingDuration(b, qint64(5000)), uint64(60));
        QCOMPARE(remainingDuration(b, qint64(1050)), uint64(10));  // 10 seconds left are 10 seconds
    }

    void editNeverExtendsWhenThePcClockIsBehind()
    {
        // the server's clock is 10 minutes ahead of this PC: a ban made a moment ago has no more than its duration left
        BanEntry b;
        b.created = 1600;
        b.duration = 3600;
        QCOMPARE(remainingDuration(b, qint64(1000)), uint64(3600));
    }

    void importedBanEndsWhenItSays()
    {
        // a long import is sent bit by bit: the time left counts from when the ban is sent, not from when it was planned
        const QJsonArray a{QJsonObject{{"name", "x"}, {"expires", 11000.0}}, QJsonObject{{"name", "y"}, {"expires", 0.0}}};
        const ImportPlan p = planImport(a, {}, 1000);
        QCOMPARE(p.add.size(), 2);
        QCOMPARE(p.add.first().duration, uint64(10000));
        QCOMPARE(remainingDuration(p.add.first(), qint64(1600)), uint64(9400));
        QCOMPARE(remainingDuration(p.add.last(), qint64(1600)), uint64(0));
    }

    void banFilterMatchesFields()
    {
        BanEntry b = ban("Spammer.*", "UID1=", 0, 0, "10.0.0.1");
        QVERIFY(banMatches(b, ""));
        QVERIFY(banMatches(b, "spammer"));
        QVERIFY(banMatches(b, "uid1"));
        QVERIFY(banMatches(b, "10.0.0"));
        QVERIFY(banMatches(b, "SPAM"));   // reason
        QVERIFY(banMatches(b, "admin"));  // invoker
        QVERIFY(!banMatches(b, "nothing"));
        QVERIFY(!banMatches(b, "spamadmin"));  // never across two fields
        // Turkish letters fold like every other search
        QVERIFY(banMatches(ban("KIZIL", "U2=", 0, 0), "kızıl"));
        QVERIFY(banMatches(ban("İSTANBUL", "U3=", 0, 0), "istanbul"));
    }

    void importSkipsUnreadableExpiry()
    {
        // an "expires" that is not a number must not become a permanent ban
        const QJsonArray a{QJsonObject{{"name", "X"}, {"expires", "1735000000"}}, QJsonObject{{"name", "Y"}}, QJsonObject{{"name", "Z"}, {"expires", 0}}};
        const ImportPlan p = planImport(a, {}, 1000);
        QCOMPARE(p.add.size(), 1);
        QCOMPARE(p.add.first().name, QString("Z"));
        QCOMPARE(p.invalid, 2);
    }

    void banExportImportRoundTrip()
    {
        const QList<BanEntry> bans{ban("A", "U1=", 1000, 3600), ban("B", "", 1000, 0, "1.2.3.4")};
        const QJsonArray a = exportBans(bans, 2000);
        QCOMPARE(a.size(), 2);
        const ImportPlan p = planImport(a, {}, 2000);
        QCOMPARE(p.add.size(), 2);
        QCOMPARE(p.add.at(0).duration, uint64(2600));  // what was left at export
        QCOMPARE(p.add.at(1).duration, uint64(0));     // permanent stays permanent
        QCOMPARE(p.add.at(1).ip, QString("1.2.3.4"));
    }

    void banImportSkipsDuplicatesAndExpired()
    {
        // Exported at t=2000 from another server; imported at t=5000.
        // A ends at 8200, B at 2500 (before the import), C is permanent.
        const QJsonArray a = exportBans({ban("A", "U1=", 1000, 7200), ban("B", "U2=", 1000, 1500), ban("C", "", 1000, 0, "1.2.3.4")}, 2000);
        const QList<BanEntry> existing{ban("C", "", 0, 0, "1.2.3.4")};
        const ImportPlan p = planImport(a, existing, 5000);
        QCOMPARE(p.duplicates, 1);  // C is already banned here
        QCOMPARE(p.expired, 1);     // B ended at 2500
        QCOMPARE(p.add.size(), 1);
        QCOMPARE(p.add.first().name, QString("A"));
        QCOMPARE(p.add.first().duration, uint64(3200));  // what is left at import time
    }

    void myTeamSpeakIdBansKept()
    {
        // a ban by myTeamSpeak ID alone: found by search, exported, imported, and not a duplicate of another one
        BanEntry m;
        m.mytsid = QStringLiteral("myts-abc");
        m.created = 1000;
        BanEntry n = m;
        n.mytsid = QStringLiteral("myts-def");
        QVERIFY(banMatches(m, "ABC"));
        const QJsonArray a = exportBans({m, n}, 2000);
        QCOMPARE(a.size(), 2);
        QCOMPARE(a.at(0).toObject().value("mytsid").toString(), QString("myts-abc"));
        const ImportPlan p = planImport(a, {}, 2000);
        QCOMPARE(p.add.size(), 2);  // two different myTeamSpeak IDs: not duplicates
        QCOMPARE(p.add.at(1).mytsid, QString("myts-def"));
        QCOMPARE(planImport(a, {m}, 2000).duplicates, 1);
        // the same UID ban with and without a myTeamSpeak ID are two bans
        BanEntry u = ban("", "U1=", 1000, 0);
        BanEntry um = u;
        um.mytsid = QStringLiteral("myts-abc");
        QCOMPARE(planImport(exportBans({um}, 2000), {u}, 2000).add.size(), 1);
    }

    void myTeamSpeakIdFormatChecked()
    {
        // the server takes only the base64 text of 32 bytes ("invalid parameter" otherwise): the Add dialog says so first
        QVERIFY(isValidMytsid(QByteArray(32, '\x07').toBase64()));
        QVERIFY(isValidMytsid(QStringLiteral("  ") + QString::fromLatin1(QByteArray(32, '\x7f').toBase64()) + QStringLiteral(" ")));
        QVERIFY(!isValidMytsid(QString::fromLatin1(QByteArray(20, '\x07').toBase64())));  // a unique ID, not a myTeamSpeak ID
        QVERIFY(!isValidMytsid(QStringLiteral("e2eMyTsIdTest123")));
        QVERIFY(!isValidMytsid(QString::fromLatin1(QByteArray(32, '\x07').toBase64()).replace(0, 1, QLatin1Char('*'))));
        QVERIFY(!isValidMytsid(QString()));
    }

    void banExportFileChecked()
    {
        QString error;
        QVERIFY(!parseBanExport("not json", &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!parseBanExport("{\"name\": \"x\"}", &error));  // an object, not a list of bans
        QVERIFY(!error.isEmpty());
        const auto ok = parseBanExport("[{\"name\": \"x\", \"expires\": 0}]", &error);
        QVERIFY(ok.has_value());
        QCOMPARE(ok->size(), 1);
    }

    void bigImportPlan()
    {
        // 20 000 bans here, 20 000 in the file (half of them the same): a hash, not a scan per entry
        QList<BanEntry> existing;
        QJsonArray file;
        for (int i = 0; i < 20000; ++i) {
            existing << ban(QStringLiteral("n%1").arg(i), QString(), 0, 0);
            file.append(QJsonObject{{"name", QStringLiteral("n%1").arg(i + 10000)}, {"expires", 0}});
        }
        const qint64 before = doatest::cpuMs();
        const ImportPlan p = planImport(file, existing, 1000);
        const qint64 took = doatest::cpuMs() - before;
        QCOMPARE(p.duplicates, 10000);
        QCOMPARE(p.add.size(), 10000);
        QVERIFY2(took < 1500, qPrintable(QStringLiteral("%1 ms").arg(took)));
    }

    void recentClientsKeepsLast100()
    {
        RecentClients r;
        for (int i = 0; i < 120; ++i) {
            RecentClient c;
            c.uid = QStringLiteral("U%1=").arg(i);
            c.nickname = QStringLiteral("N%1").arg(i);
            r.add(QStringLiteral("S"), c);
        }
        QCOMPARE(r.list(QStringLiteral("S")).size(), 100);
        QCOMPARE(r.list(QStringLiteral("S")).first().nickname, QString("N119"));  // newest first
        RecentClient again;
        again.uid = QStringLiteral("U50=");
        again.nickname = QStringLiteral("N50 again");
        r.add(QStringLiteral("S"), again);
        QCOMPARE(r.list(QStringLiteral("S")).first().nickname, QString("N50 again"));
        QCOMPARE(r.list(QStringLiteral("S")).size(), 100);  // same UID only once
        QVERIFY(r.list(QStringLiteral("other")).isEmpty());
    }
};
DOA_TEST(BanTests)
#include "test_bans.moc"
