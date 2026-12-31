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

#include "core/plugin.h"
#include "core/server_state.h"

#include <QtTest>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

using namespace doa;

namespace {
// A small faked server for ServerState: channels (id -> parent, order, name), server variables and subscriptions.
struct FakeChannel {
    uint64 id, parent, order;
    const char* name;
};
QList<FakeChannel> g_channels;
int g_serverVarReads = 0;
QByteArray g_serverName = "Server One";
unsigned g_subscribeError = ERROR_ok;
int g_rc = 0;

char* dup(const QByteArray& s)
{
    auto* p = static_cast<char*>(std::malloc(static_cast<size_t>(s.size()) + 1));
    std::memcpy(p, s.constData(), static_cast<size_t>(s.size()) + 1);
    return p;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
const FakeChannel* find(uint64 id)
{
    for (const FakeChannel& c : g_channels)
        if (c.id == id)
            return &c;
    return nullptr;
}
unsigned fakeChannelList(uint64, uint64** out)
{
    *out = static_cast<uint64*>(std::malloc(sizeof(uint64) * (static_cast<size_t>(g_channels.size()) + 1)));
    int i = 0;
    for (const FakeChannel& c : g_channels)
        (*out)[i++] = c.id;
    (*out)[i] = 0;
    return ERROR_ok;
}
unsigned fakeParent(uint64, uint64 id, uint64* out)
{
    const FakeChannel* c = find(id);
    *out = c ? c->parent : 0;
    return c ? ERROR_ok : ERROR_channel_invalid_id;
}
unsigned fakeChannelU64(uint64, uint64 id, size_t flag, uint64* out)
{
    const FakeChannel* c = find(id);
    *out = c && flag == CHANNEL_ORDER ? c->order : 0;
    return ERROR_ok;
}
unsigned fakeChannelInt(uint64, uint64, size_t, int* out)
{
    *out = 0;
    return ERROR_ok;
}
unsigned fakeChannelStr(uint64, uint64 id, size_t flag, char** out)
{
    const FakeChannel* c = find(id);
    *out = dup(c && flag == CHANNEL_NAME ? QByteArray(c->name) : QByteArray());
    return ERROR_ok;
}
unsigned fakeServerStr(uint64, size_t flag, char** out)
{
    ++g_serverVarReads;
    *out = dup(flag == VIRTUALSERVER_UNIQUE_IDENTIFIER ? QByteArray("S1=") : g_serverName);
    return ERROR_ok;
}
void fakeCreateReturnCode(const char*, char* out, size_t max)
{
    const QByteArray rc = "rc" + QByteArray::number(++g_rc);
    strncpy_s(out, max, rc.constData(), _TRUNCATE);
}
unsigned fakeSubscribeAll(uint64, const char*) { return g_subscribeError; }
unsigned fakeRequestBanList(uint64, uint64, unsigned, const char*) { return ERROR_ok; }

struct FakeTs3 {
    FakeTs3()
    {
        g_channels.clear();
        g_serverVarReads = 0;
        g_serverName = "Server One";
        g_subscribeError = ERROR_ok;
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.getChannelList = fakeChannelList;
        f.getParentChannelOfChannel = fakeParent;
        f.getChannelVariableAsUInt64 = fakeChannelU64;
        f.getChannelVariableAsInt = fakeChannelInt;
        f.getChannelVariableAsString = fakeChannelStr;
        f.getServerVariableAsString = fakeServerStr;
        f.createReturnCode = fakeCreateReturnCode;
        f.requestChannelSubscribeAll = fakeSubscribeAll;
        f.requestBanList = fakeRequestBanList;
        Plugin::instance().setFunctions(f);
    }
    ~FakeTs3() { Plugin::instance().setFunctions(TS3Functions{}); }
};
}  // namespace

class ServerStateTests : public QObject {
    Q_OBJECT
  private slots:
    void channelsInTreeOrder()
    {
        FakeTs3 fake;
        // TeamSpeak's list order is not the tree order: each channel names the one above it ("order")
        g_channels = {{3, 0, 2, "C"}, {5, 1, 4, "E"}, {1, 0, 0, "A"}, {2, 0, 1, "B"}, {4, 1, 0, "D"}, {6, 0, 99, "Lost"}};
        ServerState st;
        QStringList names;
        QList<int> depths;
        for (const ChannelInfo& c : st.channels(1)) {
            names << c.name;
            depths << c.depth;
        }
        QCOMPARE(names, (QStringList{"A", "D", "E", "B", "C", "Lost"}));  // a broken chain keeps the rest in list order
        QCOMPARE(depths, (QList<int>{0, 1, 1, 0, 0, 0}));
    }

    void channelsOfABigServerQuickly()
    {
        FakeTs3 fake;
        // 3000 sibling channels in reverse list order: the order chain is followed in one pass
        static QList<QByteArray> names;
        names.clear();
        for (int i = 1; i <= 3000; ++i)
            names << QByteArray::number(i);
        for (int i = 3000; i >= 1; --i)
            g_channels.append({uint64(i), 0, uint64(i - 1), names.at(i - 1).constData()});
        ServerState st;
        const qint64 before = doatest::cpuMs();
        const QList<ChannelInfo> all = st.channels(1);
        const qint64 took = doatest::cpuMs() - before;
        QCOMPARE(all.size(), 3000);
        QCOMPARE(all.first().name, QString("1"));
        QCOMPARE(all.last().name, QString("3000"));
        QVERIFY2(took < 1500, qPrintable(QString::number(took)));
    }

    void serverUidAndNameAreCachedPerConnection()
    {
        FakeTs3 fake;
        ServerState st;
        QCOMPARE(st.serverUid(1), QString("S1="));
        QCOMPARE(st.serverUid(1), QString("S1="));
        QCOMPARE(st.serverName(1), QString("Server One"));
        QCOMPARE(st.serverName(1), QString("Server One"));
        QCOMPARE(g_serverVarReads, 2);  // once each
        g_serverName = "Renamed";
        st.onServerEdited(1);
        QCOMPARE(st.serverName(1), QString("Renamed"));
        QCOMPARE(st.serverUid(1), QString("S1="));
        QCOMPARE(g_serverVarReads, 3);
        st.onConnectStatus(1, STATUS_DISCONNECTED);  // the tab may connect elsewhere next
        QCOMPARE(st.serverUid(1), QString("S1="));
        QCOMPARE(g_serverVarReads, 4);
    }

    void subscribeNotSentFinishesAtOnce()
    {
        FakeTs3 fake;
        g_subscribeError = ERROR_not_connected;
        ServerState st;
        int done = 0;
        st.subscribeAll(1, [&] { ++done; });
        QCOMPARE(done, 0);  // never inside the call
        QTRY_COMPARE_WITH_TIMEOUT(done, 1, 1000);  // not after the 5 s timeout
    }

    void subscribeFinishesOnDisconnect()
    {
        FakeTs3 fake;
        ServerState st;
        int done = 0;
        st.subscribeAll(1, [&] { ++done; });
        st.onConnectStatus(1, STATUS_DISCONNECTED);
        QCOMPARE(done, 1);
        QTest::qWait(50);
        QCOMPARE(done, 1);
    }

    void aPushedGroupListReplacesTheCache()
    {
        FakeTs3 fake;
        ServerState st;
        const auto ids = [](const QList<GroupInfo>& groups) {
            QList<uint64> out;
            for (const GroupInfo& g : groups)
                out << g.id;
            return out;
        };
        for (uint64 id : {6, 7, 8}) {
            st.onServerGroup(1, id, QString::number(id), 1);
            st.onChannelGroup(1, id + 10, QString::number(id), 1);
        }
        QCOMPARE(st.serverGroups(1).size(), 3);  // usable while the list is still arriving
        st.onServerGroupListFinished(1);
        st.onChannelGroupListFinished(1);
        QCOMPARE(ids(st.serverGroups(1)), (QList<uint64>{6, 7, 8}));
        // group 7 (channel group 17) is deleted: the server sends the whole list again, without being asked
        st.onServerGroup(1, 6, "renamed", 1);
        st.onServerGroup(1, 8, "8", 1);
        st.onServerGroupListFinished(1);
        st.onChannelGroup(1, 16, "6", 1);
        st.onChannelGroup(1, 18, "8", 1);
        st.onChannelGroupListFinished(1);
        QCOMPARE(ids(st.serverGroups(1)), (QList<uint64>{6, 8}));
        QCOMPARE(ids(st.channelGroups(1)), (QList<uint64>{16, 18}));
        QCOMPARE(st.serverGroupName(1, 6), QString("renamed"));
        // an end without rows says nothing; another tab has its own lists
        st.onServerGroupListFinished(1);
        st.onServerGroup(2, 99, "other", 1);
        st.onServerGroupListFinished(2);
        QCOMPARE(ids(st.serverGroups(1)), (QList<uint64>{6, 8}));
        // a list cut short by a lost connection does not mix with the next one
        st.onServerGroup(1, 50, "half", 1);
        st.onConnectStatus(1, STATUS_DISCONNECTED);
        QVERIFY(st.serverGroups(1).isEmpty());
        st.onServerGroup(1, 6, "6", 1);
        st.onServerGroupListFinished(1);
        QCOMPARE(ids(st.serverGroups(1)), (QList<uint64>{6}));
    }

    void callbackExceptionsStayInside()
    {
        // ban list and subscription callbacks run outside the module bus: an exception must not reach TeamSpeak
        FakeTs3 fake;
        ServerState st;
        int subscribed = 0, listed = 0;
        st.subscribeAll(1, [&] {
            ++subscribed;
            throw std::runtime_error("subscribe boom");
        });
        st.requestBanList(1, [&](const QList<BanEntry>&, const QString&) {
            ++listed;
            throw std::runtime_error("ban boom");
        });
        st.onConnectStatus(1, STATUS_DISCONNECTED);  // both finish here
        QCOMPARE(subscribed, 1);  // both ran: their exceptions were thrown and stayed inside
        QCOMPARE(listed, 1);
    }
};
DOA_TEST(ServerStateTests)

#include "test_server_state.moc"
