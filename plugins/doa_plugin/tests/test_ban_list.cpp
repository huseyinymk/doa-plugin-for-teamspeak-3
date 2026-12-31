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

#include "core/plugin.h"
#include "core/server_state.h"

#include <QtTest>
#include <cstring>

using namespace doa;

namespace {
// A few TeamSpeak functions faked: return codes "rc1", "rc2"… and the ban list requests that were sent.
int g_rc = 0;
QList<QByteArray> g_sent;
unsigned g_localError = ERROR_ok;

void fakeCreateReturnCode(const char*, char* out, size_t max)
{
    const QByteArray rc = "rc" + QByteArray::number(++g_rc);
    strncpy_s(out, max, rc.constData(), _TRUNCATE);
}
unsigned fakeRequestBanList(uint64, uint64, unsigned, const char* rc)
{
    g_sent << QByteArray(rc);
    return g_localError;
}

struct FakeTs3 {
    FakeTs3()
    {
        g_rc = 0;
        g_sent.clear();
        g_localError = ERROR_ok;
        TS3Functions f{};
        f.createReturnCode = fakeCreateReturnCode;
        f.requestBanList = fakeRequestBanList;
        Plugin::instance().setFunctions(f);
    }
    ~FakeTs3() { Plugin::instance().setFunctions(TS3Functions{}); }
};

struct Result {
    int calls = 0;
    QList<BanEntry> entries;
    QString error;
};

BanEntry ban(uint64 id)
{
    BanEntry b;
    b.id = id;
    b.name = QStringLiteral("x%1").arg(id);
    return b;
}

ServerErrorEvent answer(const QByteArray& rc, unsigned error, const QString& msg = QStringLiteral("ok"))
{
    return ServerErrorEvent{1, error, msg, QString::fromUtf8(rc), {}, 0};
}
}  // namespace

class BanListTests : public QObject {
    Q_OBJECT
  private slots:
    void errorIsNotACompleteList()
    {
        // no permission (or flood): callers must not take what arrived for the whole list
        FakeTs3 fake;
        ServerState st;
        Result r;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++r.calls, r.entries = e, r.error = err; });
        QCOMPARE(g_sent.size(), 1);
        st.onBan(1, ban(5));
        QVERIFY(st.onServerError(answer(g_sent.first(), ERROR_permissions_client_insufficient, "insufficient client permissions")));
        QCOMPARE(r.calls, 1);
        QVERIFY(!r.error.isEmpty());
    }

    void emptyResultIsAnEmptyList()
    {
        FakeTs3 fake;
        ServerState st;
        Result r;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++r.calls, r.entries = e, r.error = err; });
        QVERIFY(st.onServerError(answer(g_sent.first(), ERROR_database_empty_result, "database empty result set")));
        QCOMPARE(r.calls, 1);
        QVERIFY(r.error.isEmpty());
        QVERIFY(r.entries.isEmpty());
    }

    void timeoutIsAnError()
    {
        FakeTs3 fake;
        ServerState st;
        st.setBanListTimeoutMs(50);
        Result r;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++r.calls, r.entries = e, r.error = err; });
        st.onBan(1, ban(5));
        QTRY_COMPARE(r.calls, 1);
        QVERIFY(!r.error.isEmpty());
    }

    void oneRequestPerTabAtATime()
    {
        // ban rows carry no return code: a second request on the same tab waits, so rows never mix
        FakeTs3 fake;
        ServerState st;
        Result a, b;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++a.calls, a.entries = e, a.error = err; });
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++b.calls, b.entries = e, b.error = err; });
        QCOMPARE(g_sent.size(), 1);
        st.onBan(1, ban(5));
        QVERIFY(st.onServerError(answer(g_sent.first(), ERROR_ok)));
        QCOMPARE(a.calls, 1);
        QCOMPARE(a.entries.size(), 1);
        QCOMPARE(g_sent.size(), 2);  // now the second one
        st.onBan(1, ban(6));
        st.onBan(1, ban(7));
        QVERIFY(st.onServerError(answer(g_sent.last(), ERROR_ok)));
        QCOMPARE(b.calls, 1);
        QCOMPARE(b.entries.size(), 2);
        QVERIFY(a.error.isEmpty() && b.error.isEmpty());
    }

    void requestFromACallbackWaitsItsTurn()
    {
        // a done callback asking for the list again must not jump the queue (two requests in flight mix rows)
        FakeTs3 fake;
        ServerState st;
        Result a, b, c;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) {
            ++a.calls, a.entries = e, a.error = err;
            st.requestBanList(1, [&](const QList<BanEntry>& e2, const QString& err2) { ++c.calls, c.entries = e2, c.error = err2; });
        });
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++b.calls, b.entries = e, b.error = err; });
        QVERIFY(st.onServerError(answer(g_sent.first(), ERROR_ok)));
        QCOMPARE(g_sent.size(), 2);  // only B, the one waiting longest
        QVERIFY(st.onServerError(answer(g_sent.last(), ERROR_ok)));
        QCOMPARE(b.calls, 1);
        QCOMPARE(g_sent.size(), 3);  // now C
        QVERIFY(st.onServerError(answer(g_sent.last(), ERROR_ok)));
        QCOMPARE(c.calls, 1);
    }

    void disconnectEndsEveryRequestOfTheTab()
    {
        FakeTs3 fake;
        ServerState st;
        Result a, b;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++a.calls, a.entries = e, a.error = err; });
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++b.calls, b.entries = e, b.error = err; });
        st.onConnectStatus(1, STATUS_DISCONNECTED);
        QCOMPARE(a.calls, 1);
        QCOMPARE(b.calls, 1);
        QVERIFY(!a.error.isEmpty() && !b.error.isEmpty());
        QCOMPARE(g_sent.size(), 1);  // nothing more is sent to a closed connection
    }

    void rowsKeepALongListAlive()
    {
        FakeTs3 fake;
        ServerState st;
        st.setBanListTimeoutMs(1000);
        Result r;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++r.calls, r.entries = e, r.error = err; });
        for (int i = 0; i < 5; ++i) {  // 1.25 s of rows, never near a second of silence (the PC may be busy)
            QTest::qWait(250);
            st.onBan(1, ban(10 + i));
        }
        QCOMPARE(r.calls, 0);
        QVERIFY(st.onServerError(answer(g_sent.first(), ERROR_ok)));
        QCOMPARE(r.calls, 1);
        QVERIFY(r.error.isEmpty());
        QCOMPARE(r.entries.size(), 5);
    }

    void lateRowsOfATimedOutListAreDropped()
    {
        // rows carry no return code: what still arrives for a list that timed out must not land in the next one
        FakeTs3 fake;
        ServerState st;
        st.setBanListTimeoutMs(50);
        st.setBanListDrainMs(600);
        Result a, b;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++a.calls, a.entries = e, a.error = err; });
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++b.calls, b.entries = e, b.error = err; });
        QTRY_COMPARE(a.calls, 1);
        st.setBanListTimeoutMs(5000);  // B itself must not time out before its answer below
        QCOMPARE(g_sent.size(), 1);  // B waits until the late rows had their time
        st.onBan(1, ban(99));        // late row of A
        QTRY_COMPARE(g_sent.size(), 2);
        QVERIFY(st.onServerError(answer(g_sent.last(), ERROR_database_empty_result)));
        QCOMPARE(b.calls, 1);
        QVERIFY(b.entries.isEmpty());
    }

    void localErrorIsReported()
    {
        FakeTs3 fake;
        g_localError = ERROR_not_connected;
        ServerState st;
        Result r;
        st.requestBanList(1, [&](const QList<BanEntry>& e, const QString& err) { ++r.calls, r.entries = e, r.error = err; });
        QTRY_COMPARE(r.calls, 1);
        QVERIFY(!r.error.isEmpty());
    }
};
DOA_TEST(BanListTests)
#include "test_ban_list.moc"
