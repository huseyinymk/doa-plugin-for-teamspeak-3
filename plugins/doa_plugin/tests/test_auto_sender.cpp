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

#include "core/hub.h"
#include "core/module.h"
#include "core/plugin.h"
#include "modules/protection/auto_sender.h"

#include <QElapsedTimer>
#include <QtTest>
#include <cstring>

using namespace doa;

namespace {
int g_rc = 0;
void fakeCreateReturnCode(const char*, char* out, size_t max)
{
    const QByteArray rc = "auto" + QByteArray::number(++g_rc);
    strncpy_s(out, max, rc.constData(), _TRUNCATE);
}

struct FakeTs3 {
    FakeTs3()
    {
        TS3Functions f{};
        f.createReturnCode = fakeCreateReturnCode;
        Plugin::instance().setFunctions(f);
    }
    ~FakeTs3()
    {
        emit Hub::instance().connectStatusChanged(kTab, STATUS_DISCONNECTED);  // nothing of this test stays queued
        Plugin::instance().setFunctions(TS3Functions{});
    }
    static constexpr uint64 kTab = 77;
};

class DummyModule : public Module {
  public:
    QString id() const override { return QStringLiteral("dummy"); }
};

ServerErrorEvent answer(const QByteArray& rc, unsigned error)
{
    return ServerErrorEvent{FakeTs3::kTab, error, error == ERROR_ok ? QStringLiteral("ok") : QStringLiteral("flood"), QString::fromUtf8(rc), {}, 0};
}
}  // namespace

// The paced sender of the automatic protection commands.
class AutoSenderTests : public QObject {
    Q_OBJECT
  private slots:
    void floodErrorSendsTheSameCommandAgainLater()
    {
        FakeTs3 fake;
        DummyModule m;
        QList<QByteArray> sent;
        QList<unsigned> results;
        AutoSender::instance().send(
            &m, FakeTs3::kTab, [&](const QByteArray& rc) { sent << rc; return unsigned(ERROR_ok); },
            [&](unsigned e, const QString&) { results << e; });
        QCOMPARE(sent.size(), 1);  // Flood Protection off: at once
        QElapsedTimer t;
        t.start();
        emit Hub::instance().serverError(answer(sent.at(0), ERROR_client_is_flooding));
        QCOMPARE(sent.size(), 1);  // not again at once: that would flood again
        QVERIFY(results.isEmpty());  // a retry, not a failure
        QTRY_COMPARE_WITH_TIMEOUT(sent.size(), 2, 4000);
        QVERIFY(t.elapsed() >= 900);
        emit Hub::instance().serverError(answer(sent.at(1), ERROR_ok));
        QCOMPARE(results, QList<unsigned>{ERROR_ok});
    }

    void laterCommandsWaitAfterAFlood()
    {
        FakeTs3 fake;
        DummyModule m;
        QList<QByteArray> sent;
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray& rc) { sent << rc; return unsigned(ERROR_ok); });
        emit Hub::instance().serverError(answer(sent.at(0), ERROR_client_is_flooding));
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray& rc) { sent << "second" + rc; return unsigned(ERROR_ok); });
        QCOMPARE(sent.size(), 1);  // the server is counting: the next command waits too
        QTRY_COMPARE_WITH_TIMEOUT(sent.size(), 3, 6000);
        QVERIFY(!sent.at(1).startsWith("second"));  // the refused one first
    }

    void urgentGoesFirst()
    {
        FakeTs3 fake;
        DummyModule m;
        QStringList order;
        QList<QByteArray> rcs;
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray& rc) { rcs << rc; order << "a"; return unsigned(ERROR_ok); });
        emit Hub::instance().serverError(answer(rcs.at(0), ERROR_client_is_flooding));  // now everything waits
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray&) { order << "b"; return unsigned(ERROR_ok); });
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray&) { order << "urgent"; return unsigned(ERROR_ok); }, {}, true);
        QTRY_COMPARE_WITH_TIMEOUT(order.size(), 2, 4000);
        QCOMPARE(order.at(1), QString("urgent"));
    }

    void skippedOrFailedLocallyNeedsNoAnswer()
    {
        FakeTs3 fake;
        DummyModule m;
        QList<unsigned> results;
        int calls = 0;
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray&) { ++calls; return kAutoSkipped; }, [&](unsigned e, const QString&) { results << e; });
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray&) { ++calls; return unsigned(ERROR_not_connected); },
                                    [&](unsigned e, const QString&) { results << e; });
        QCOMPARE(calls, 2);
        QCOMPARE(results, QList<unsigned>{ERROR_not_connected});  // a skipped one is not a failure
    }

    void disabledModuleSendsNothing()
    {
        FakeTs3 fake;
        DummyModule m;
        m.setDisabledByGuard(QStringLiteral("test"));
        int calls = 0;
        AutoSender::instance().send(&m, FakeTs3::kTab, [&](const QByteArray&) { ++calls; return unsigned(ERROR_ok); });
        QCOMPARE(calls, 0);
    }

    void disconnectDropsQueueAndAnswers()
    {
        FakeTs3 fake;
        DummyModule m;
        QList<QByteArray> sent;
        QList<unsigned> results;
        AutoSender::instance().send(
            &m, FakeTs3::kTab, [&](const QByteArray& rc) { sent << rc; return unsigned(ERROR_ok); }, [&](unsigned e, const QString&) { results << e; });
        emit Hub::instance().serverError(answer(sent.at(0), ERROR_client_is_flooding));
        emit Hub::instance().connectStatusChanged(FakeTs3::kTab, STATUS_DISCONNECTED);
        QTest::qWait(1500);
        QCOMPARE(sent.size(), 1);  // the retry was dropped with the connection
        QVERIFY(results.isEmpty());
    }
};
DOA_TEST(AutoSenderTests)

#include "test_auto_sender.moc"
