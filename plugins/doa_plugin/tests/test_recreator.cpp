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
#include "modules/backup/channel_recreator.h"

#include <QMap>
#include <QSet>
#include <QThread>
#include <QtTest>
#include <cstdlib>
#include <cstring>

using namespace doa;

namespace {
// The TeamSpeak functions the recreator uses, faked: one connected tab (server "S1", me = client 7), channels that
// exist (id -> parent, name), and the channel creations that were sent.
int g_rc = 0;
unsigned g_createError = ERROR_ok;
QString g_serverUid = QStringLiteral("S1");
QHash<uint64, QPair<uint64, QString>> g_channels;
QStringList g_created;  // names sent with flushChannelCreation
QString g_pendingName;
QByteArray g_createRc;  // of the last creation
int g_status = STATUS_CONNECTION_ESTABLISHED;
struct PermRequest {
    QByteArray rc;
    int count = 0;
    unsigned firstId = 0;
    uint64 channel = 0;
    QList<QPair<unsigned, int>> values;  // permission id, value
};
QList<PermRequest> g_perms;  // permission requests, in the order they were sent
QMap<size_t, QString> g_set;  // the variables of the channel being created: flag -> value
QList<QMap<size_t, QString>> g_sets;  // of every creation sent
QList<uint64> g_parents;
int g_encryptionMode = 0;

char* heapCopy(const QByteArray& b)
{
    char* p = static_cast<char*>(std::malloc(static_cast<size_t>(b.size()) + 1));
    std::memcpy(p, b.constData(), static_cast<size_t>(b.size()) + 1);
    return p;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
void fakeReturnCode(const char*, char* out, size_t max) { strncpy_s(out, max, ("rc" + QByteArray::number(++g_rc)).constData(), _TRUNCATE); }
unsigned fakeStatus(uint64, int* status)
{
    *status = g_status;
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t flag, char** out)
{
    *out = heapCopy(flag == VIRTUALSERVER_UNIQUE_IDENTIFIER ? g_serverUid.toUtf8() : QByteArray("Server"));
    return ERROR_ok;
}
unsigned fakeServerInt(uint64, size_t flag, int* v)
{
    *v = flag == VIRTUALSERVER_CODEC_ENCRYPTION_MODE ? g_encryptionMode : 0;
    return ERROR_ok;
}
unsigned fakeClientId(uint64, anyID* id)
{
    *id = 7;
    return ERROR_ok;
}
uint64 g_myChannel = 0;
QList<uint64> g_moves;  // channels I was moved to
unsigned fakeChannelOfClient(uint64, anyID, uint64* c)
{
    *c = g_myChannel;
    return ERROR_ok;
}
unsigned fakeMove(uint64, anyID, uint64 channel, const char*, const char*)
{
    g_moves << channel;
    return ERROR_ok;
}
unsigned fakeChannelList(uint64, uint64** out)
{
    auto* ids = static_cast<uint64*>(std::malloc(sizeof(uint64) * (static_cast<size_t>(g_channels.size()) + 1)));
    int i = 0;
    for (auto it = g_channels.cbegin(); it != g_channels.cend(); ++it)
        ids[i++] = it.key();
    ids[i] = 0;
    *out = ids;
    return ERROR_ok;
}
unsigned fakeChannelString(uint64, uint64 cid, size_t flag, char** out)
{
    if (flag != CHANNEL_NAME || !g_channels.contains(cid))
        return ERROR_channel_invalid_id;
    *out = heapCopy(g_channels.value(cid).second.toUtf8());
    return ERROR_ok;
}
unsigned fakeChannelInt(uint64, uint64, size_t, int* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeChannelU64(uint64, uint64, size_t, uint64* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeParent(uint64, uint64 cid, uint64* parent)
{
    *parent = g_channels.value(cid).first;
    return ERROR_ok;
}
unsigned fakeSetString(uint64, uint64, size_t flag, const char* v)
{
    if (flag == CHANNEL_NAME)
        g_pendingName = QString::fromUtf8(v);
    g_set.insert(flag, QString::fromUtf8(v));
    return flag == CHANNEL_NAME ? g_createError : ERROR_ok;
}
unsigned fakeSetInt(uint64, uint64, size_t flag, int v)
{
    g_set.insert(flag, QString::number(v));
    return ERROR_ok;
}
unsigned fakeSetU64(uint64, uint64, size_t flag, uint64 v)
{
    g_set.insert(flag, QString::number(v));
    return ERROR_ok;
}
unsigned fakeFlush(uint64, uint64 parent, const char* rc)
{
    g_created << g_pendingName;
    g_sets << g_set;
    g_set.clear();
    g_parents << parent;
    g_createRc = rc;
    return ERROR_ok;
}
unsigned fakeAddPerm(uint64, uint64 channel, const unsigned* ids, const int* values, int count, const char* rc)
{
    PermRequest r{QByteArray(rc), count, count ? ids[0] : 0, channel, {}};
    for (int i = 0; i < count; ++i)
        r.values.append({ids[i], values[i]});
    g_perms.append(r);
    return ERROR_ok;
}

struct FakeTs3 {
    FakeTs3()
    {
        g_rc = 0;
        g_createError = ERROR_ok;
        g_serverUid = QStringLiteral("S1");
        Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);  // no server cached from an earlier test
        g_channels.clear();
        g_created.clear();
        g_perms.clear();
        g_set.clear();
        g_sets.clear();
        g_parents.clear();
        g_encryptionMode = 0;
        g_myChannel = 0;
        g_moves.clear();
        g_status = STATUS_CONNECTION_ESTABLISHED;
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.createReturnCode = fakeReturnCode;
        f.getConnectionStatus = fakeStatus;
        f.getServerVariableAsString = fakeServerString;
        f.getServerVariableAsInt = fakeServerInt;
        f.getClientID = fakeClientId;
        f.getChannelOfClient = fakeChannelOfClient;
        f.getChannelList = fakeChannelList;
        f.getChannelVariableAsString = fakeChannelString;
        f.getChannelVariableAsInt = fakeChannelInt;
        f.getChannelVariableAsUInt64 = fakeChannelU64;
        f.getParentChannelOfChannel = fakeParent;
        f.setChannelVariableAsString = fakeSetString;
        f.setChannelVariableAsInt = fakeSetInt;
        f.setChannelVariableAsUInt64 = fakeSetU64;
        f.flushChannelCreation = fakeFlush;
        f.requestChannelAddPerm = fakeAddPerm;
        f.requestClientMove = fakeMove;
        Plugin::instance().setFunctions(f);
    }
    ~FakeTs3() { Plugin::instance().setFunctions(TS3Functions{}); }
};

ChannelRecreator::Item item(uint64 id, uint64 parent, const QString& name)
{
    ChannelRecreator::Item i;
    i.s.id = id;
    i.s.parent = parent;
    i.s.name = name;
    i.s.permsKnown = true;  // no permissions to send
    i.key = QString::number(id);
    return i;
}

ServerErrorEvent answerTo(const QByteArray& rc, unsigned error = ERROR_ok) { return {1, error, "text", QString::fromUtf8(rc), {}, 0}; }
}  // namespace

class RecreatorTests : public QObject {
    Q_OBJECT
  private slots:
    void failedParentFailsThousandsOfChildrenWithoutRecursion()
    {
        // the parent cannot be created; its 30 000 sub-channels fail at once (a loop, not one call level per channel)
        FakeTs3 fake;
        g_createError = ERROR_parameter_invalid;
        QList<ChannelRecreator::Item> items{item(1, 0, "Top")};
        for (uint64 i = 0; i < 30000; ++i)
            items << item(100 + i, 1, "c");
        int calls = 0;
        ChannelRecreator::Result result;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", items, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
        r->start();
        QCOMPARE(calls, 1);
        QCOMPARE(result.failures.size(), 30001);
        QVERIFY(result.failures.last().contains("parent"));
    }

    void aRecreatedChannelGetsEverythingItHad()
    {
        // every setting has a value of its own, so that none can stand in for another
        FakeTs3 fake;
        g_encryptionMode = CODEC_ENCRYPTION_PER_CHANNEL;
        g_channels.insert(5, {0, "Parent"});
        g_channels.insert(6, {5, "Above"});
        ChannelRecreator::Item i = item(11, 5, "Room");
        ChannelSnapshot& c = i.s;
        c.order = 6;
        c.topic = "a topic";
        c.description = "a description";
        c.phonetic = "ruum";
        c.codec = 5;
        c.quality = 9;
        c.maxUnlimited = false;
        c.maxClients = 7;
        c.familyUnlimited = false;
        c.maxFamilyClients = 12;
        c.neededTalkPower = 30;
        c.deleteDelay = 600;  // (temporary)
        c.codecUnencrypted = 1;
        c.bannerUrl = "https://example.invalid/b.png";
        c.bannerMode = 2;
        c.perms = {{101, 75, false, false}, {202, -1, false, false}};
        i.password = "secret";
        QObject owner;
        ChannelRecreator::Result result;
        auto* r = new ChannelRecreator(1, "S1", {i}, {}, [&](const ChannelRecreator::Result& res) { result = res; }, &owner);
        r->start();
        QCOMPARE(g_parents, QList<uint64>{5});
        const QMap<size_t, QString> want{{CHANNEL_NAME, "Room"},
                                         {CHANNEL_TOPIC, "a topic"},
                                         {CHANNEL_DESCRIPTION, "a description"},
                                         {CHANNEL_NAME_PHONETIC, "ruum"},
                                         {CHANNEL_CODEC, "5"},
                                         {CHANNEL_CODEC_QUALITY, "9"},
                                         {CHANNEL_FLAG_MAXCLIENTS_UNLIMITED, "0"},
                                         {CHANNEL_MAXCLIENTS, "7"},
                                         {CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED, "0"},
                                         {CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED, "0"},
                                         {CHANNEL_MAXFAMILYCLIENTS, "12"},
                                         {CHANNEL_FLAG_PERMANENT, "0"},
                                         {CHANNEL_FLAG_SEMI_PERMANENT, "0"},
                                         {CHANNEL_NEEDED_TALK_POWER, "30"},
                                         {CHANNEL_DELETE_DELAY, "600"},
                                         {CHANNEL_CODEC_IS_UNENCRYPTED, "1"},
                                         {CHANNEL_BANNER_GFX_URL, "https://example.invalid/b.png"},
                                         {CHANNEL_BANNER_MODE, "2"},
                                         {CHANNEL_ORDER, "6"},
                                         {CHANNEL_PASSWORD, "secret"}};  // (CHANNEL_FLAG_PASSWORD follows; set, TeamSpeak logs "Setting invalid flag")
        QCOMPARE(g_sets.size(), 1);
        for (auto it = want.cbegin(); it != want.cend(); ++it)
            QVERIFY2(g_sets.first().value(it.key()) == it.value(), qPrintable(QStringLiteral("variable %1 is \"%2\", not \"%3\"").arg(it.key()).arg(g_sets.first().value(it.key()), it.value())));
        QCOMPARE(g_sets.first().keys(), want.keys());
        g_channels.insert(71, {5, "Room"});
        r->onChannelCreated(1, 71, 5, 7);
        QCOMPARE(g_perms.size(), 1);
        QCOMPARE(g_perms.first().channel, uint64(71));
        QCOMPARE(g_perms.first().values, (QList<QPair<unsigned, int>>{{101, 75}, {202, -1}}));
        r->onServerError(answerTo(g_perms.first().rc));
        QCOMPARE(result.oldToNew.value(11), uint64(71));
    }

    void whatAChannelDidNotHaveIsNotSet()
    {
        FakeTs3 fake;
        g_encryptionMode = CODEC_ENCRYPTION_FORCED_ON;
        ChannelRecreator::Item i = item(11, 0, "Room");
        i.s.permanent = true;
        i.s.maxClients = 7;  // (left over: unlimited counts)
        i.s.familyUnlimited = false;
        i.s.familyInherited = true;
        i.s.maxFamilyClients = 12;
        i.s.deleteDelay = 600;  // only for temporary channels
        i.s.codecUnencrypted = 1;  // the server decides it for all channels
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {i}, {}, [](const ChannelRecreator::Result&) {}, &owner);
        r->start();
        QCOMPARE(g_sets.size(), 1);
        const auto& set = g_sets.first();
        QCOMPARE(set.value(CHANNEL_FLAG_PERMANENT), QString("1"));
        QCOMPARE(set.value(CHANNEL_FLAG_MAXCLIENTS_UNLIMITED), QString("1"));
        QCOMPARE(set.value(CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED), QString("1"));
        for (size_t flag : std::initializer_list<size_t>{CHANNEL_TOPIC, CHANNEL_DESCRIPTION, CHANNEL_NAME_PHONETIC, CHANNEL_MAXCLIENTS, CHANNEL_MAXFAMILYCLIENTS, CHANNEL_NEEDED_TALK_POWER,
                            CHANNEL_CODEC_IS_UNENCRYPTED, CHANNEL_BANNER_GFX_URL, CHANNEL_BANNER_MODE, CHANNEL_PASSWORD})
            QVERIFY2(!set.contains(flag), qPrintable(QString::number(flag)));
        QVERIFY(!set.contains(CHANNEL_DELETE_DELAY));
    }

    void aCopyTakesEverySettingFromItsOwnVariable()
    {
        // each variable answers with a value made from its number
        FakeTs3 fake;
        TS3Functions f = ts3();
        f.getParentChannelOfChannel = [](uint64, uint64, uint64* parent) -> unsigned { return *parent = 5, ERROR_ok; };
        f.getChannelVariableAsString = [](uint64, uint64, size_t flag, char** out) -> unsigned { return *out = heapCopy("text " + QByteArray::number(static_cast<int>(flag))), ERROR_ok; };
        f.getChannelVariableAsInt = [](uint64, uint64, size_t flag, int* v) -> unsigned {
            static const QSet<size_t> yes{CHANNEL_FLAG_SEMI_PERMANENT, CHANNEL_FLAG_PASSWORD, CHANNEL_FLAG_MAXFAMILYCLIENTS_INHERITED};
            static const QSet<size_t> no{CHANNEL_FLAG_PERMANENT, CHANNEL_FLAG_MAXCLIENTS_UNLIMITED, CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED, CHANNEL_CODEC_IS_UNENCRYPTED};
            *v = yes.contains(flag) ? 1 : no.contains(flag) ? 0 : flag == CHANNEL_CODEC_LATENCY_FACTOR ? 3 : 1000 + static_cast<int>(flag);
            return ERROR_ok;
        };
        f.getChannelVariableAsUInt64 = [](uint64, uint64, size_t flag, uint64* v) -> unsigned { return *v = 1000 + flag, ERROR_ok; };
        Plugin::instance().setFunctions(f);
        const ChannelSnapshot c = Plugin::instance().state().snapshot(1, 11);
        const auto text = [](size_t flag) { return QStringLiteral("text %1").arg(flag); };
        const auto number = [](size_t flag) { return 1000 + static_cast<int>(flag); };
        QCOMPARE(c.id, uint64(11));
        QCOMPARE(c.parent, uint64(5));
        QCOMPARE(c.order, uint64(number(CHANNEL_ORDER)));
        QCOMPARE(c.name, text(CHANNEL_NAME));
        QCOMPARE(c.topic, text(CHANNEL_TOPIC));
        QCOMPARE(c.description, text(CHANNEL_DESCRIPTION));
        QCOMPARE(c.phonetic, text(CHANNEL_NAME_PHONETIC));
        QVERIFY(!c.permanent && c.semiPermanent && c.password);
        QVERIFY(!c.maxUnlimited && !c.familyUnlimited && c.familyInherited);
        QCOMPARE(c.codec, number(CHANNEL_CODEC));
        QCOMPARE(c.quality, number(CHANNEL_CODEC_QUALITY));
        QCOMPARE(c.maxClients, number(CHANNEL_MAXCLIENTS));
        QCOMPARE(c.maxFamilyClients, number(CHANNEL_MAXFAMILYCLIENTS));
        QCOMPARE(c.neededTalkPower, number(CHANNEL_NEEDED_TALK_POWER));
        QCOMPARE(c.deleteDelay, number(CHANNEL_DELETE_DELAY));
        QCOMPARE(c.latencyFactor, 3);
        QCOMPARE(c.codecUnencrypted, 0);
        QCOMPARE(c.bannerUrl, text(CHANNEL_BANNER_GFX_URL));
        QCOMPARE(c.bannerMode, number(CHANNEL_BANNER_MODE));
        QCOMPARE(c.iconId, qint64(number(CHANNEL_ICON_ID)));
    }

    void onlyCreatedChannelsAreAtTheTopLevel()
    {
        // its parent is gone: it goes to the top level, but the server refuses the name there
        FakeTs3 fake;
        ChannelRecreator::Result result;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(11, 10, "Child"), item(12, 10, "Other")}, {}, [&](const ChannelRecreator::Result& res) { result = res; }, &owner);
        r->start();
        r->onServerError(answerTo(g_createRc, ERROR_channel_name_inuse));
        QCOMPARE(g_created, (QStringList{"Child", "Other"}));
        g_channels.insert(72, {0, "Other"});
        r->onChannelCreated(1, 72, 0, 7);
        QCOMPARE(result.failures.size(), 1);
        QCOMPARE(result.topLevel, QStringList{"Other"});
    }

    void parentMadeAgainByHandTakesTheChildren()
    {
        // somebody created "Top" again meanwhile: the server refuses the second one, its sub-channels go below the new one
        FakeTs3 fake;
        g_channels.insert(70, {0, "Top"});
        ChannelRecreator::Item child = item(11, 10, "Child");
        child.s.path = "Top / Child";
        ChannelRecreator::Result result;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(10, 0, "Top"), child}, {}, [&](const ChannelRecreator::Result& res) { result = res; }, &owner);
        r->start();
        QCOMPARE(g_created, QStringList{"Top"});
        r->onServerError(answerTo(g_createRc, ERROR_channel_name_inuse));
        QCOMPARE(g_created, (QStringList{"Top", "Child"}));
        g_channels.insert(71, {70, "Child"});
        r->onChannelCreated(1, 71, 70, 7);
        QCOMPARE(result.oldToNew.value(11), uint64(71));
        QCOMPARE(result.failures.size(), 1);  // ("Top" itself)
    }

    void dueTimeoutOfTheLastItemDoesNotFailTheNext()
    {
        // the first item's answer arrives when its timeout is already due: that timeout must not fire for item two
        FakeTs3 fake;
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A"), item(2, 0, "B")}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; },
                                       &owner);
        r->setAnswerTimeoutMs(20);
        r->start();
        QCOMPARE(g_created, QStringList{"A"});
        QThread::msleep(60);  // the timeout of "A" is due now, not yet delivered
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);  // "A" announced: on to "B"
        QCOMPARE(g_created, (QStringList{"A", "B"}));
        r->setAnswerTimeoutMs(5000);  // (for any later item)
        QCoreApplication::processEvents();
        QCOMPARE(calls, 0);  // "B" still waits for its own answer
        QVERIFY(result.failures.isEmpty());
        g_channels.insert(51, {0, "B"});
        r->onChannelCreated(1, 51, 0, 7);
        QCOMPARE(calls, 1);
        QVERIFY(result.failures.isEmpty());
        QCOMPARE(result.oldToNew.value(2), uint64(51));
    }

    void otherServerOnTheSameTabCreatesNothing()
    {
        // the tab reconnected to another server: nothing more is created there
        FakeTs3 fake;
        ChannelRecreator::Result result;
        QObject owner;
        g_serverUid = QStringLiteral("S2");
        Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);  // a reconnect: the tab's cached server is dropped
        auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A")}, {}, [&](const ChannelRecreator::Result& res) { result = res; }, &owner);
        r->start();
        QVERIFY(g_created.isEmpty());
        QCOMPARE(result.failures.size(), 1);
    }

    void parentRecreatedInAnEarlierRunIsUsed()
    {
        // the old parent 10 was recreated as 60 in an earlier run: the child goes under 60, not to the top level
        FakeTs3 fake;
        g_channels.insert(60, {0, "Top"});
        RecreateContext ctx;
        ctx.newIds = {{10, 60}};
        ChannelRecreator::Result result;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(11, 10, "Child")}, ctx, [&](const ChannelRecreator::Result& res) { result = res; }, &owner);
        r->start();
        QCOMPARE(g_created, QStringList{"Child"});
        g_channels.insert(61, {60, "Child"});
        r->onChannelCreated(1, 61, 60, 7);  // announced under 60: it matches the expected parent
        QCOMPARE(result.oldToNew.value(11), uint64(61));
        QVERIFY(result.topLevel.isEmpty());
    }

    void refusedChunkIsSentOneByOne()
    {
        // one permission of a chunk is refused: the 50 follow one at a time, never as a burst
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        for (unsigned id = 1; id <= 50; ++id)
            a.s.perms.append({id, 1, false, false});
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
        r->start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        QCOMPARE(g_perms.size(), 1);
        QCOMPARE(g_perms.last().count, 50);
        r->onServerError(answerTo(g_perms.last().rc, ERROR_parameter_invalid));
        for (int i = 0; i < 50; ++i) {
            QTRY_COMPARE(g_perms.size(), 2 + i);  // the next one only after an answer
            QCOMPARE(g_perms.last().count, 1);
            QCOMPARE(g_perms.last().firstId, unsigned(i + 1));
            r->onServerError(answerTo(g_perms.last().rc, i == 20 ? ERROR_parameter_invalid : ERROR_ok));
        }
        QTRY_COMPARE(calls, 1);
        QCOMPARE(result.permFailures, 1);
    }

    void permissionTimeLimitStartsAgainWithEveryAnswer()
    {
        // each request answered in time, all together much longer than one time limit: nothing counts as lost
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        for (unsigned id = 1; id <= 5; ++id)
            a.s.perms.append({id, 1, false, false});
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
        r->setAnswerTimeoutMs(300);
        r->setFloodRetryMs(200);
        r->start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        // flooding twice (longer than the limit together), then the chunk is refused and the five go one by one
        for (int i = 0; i < 2; ++i) {
            const int before = g_perms.size();
            r->onServerError(answerTo(g_perms.last().rc, ERROR_client_is_flooding));
            QTRY_COMPARE(g_perms.size(), before + 1);
            QCOMPARE(g_perms.last().count, 5);
        }
        r->onServerError(answerTo(g_perms.last().rc, ERROR_parameter_invalid));
        for (int i = 0; i < 5; ++i) {
            QTRY_COMPARE(g_perms.size(), 4 + i);
            QTest::qWait(150);
            QCOMPARE(calls, 0);
            r->onServerError(answerTo(g_perms.last().rc));
        }
        QTRY_COMPARE(calls, 1);
        QCOMPARE(result.permFailures, 0);
    }

    void cancelFinishesTheChannelThatIsOnItsWay()
    {
        // the server is creating it already: without its permissions a private channel would stand open
        for (const bool created : {false, true}) {
            FakeTs3 fake;
            ChannelRecreator::Item a = item(1, 0, "A");
            for (unsigned id = 1; id <= 60; ++id)
                a.s.perms.append({id, 1, false, false});
            ChannelRecreator::Result result;
            int calls = 0;
            QObject owner;
            auto* r = new ChannelRecreator(1, "S1", {a, item(2, 0, "B")}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
            r->start();
            g_channels.insert(50, {0, "A"});
            if (!created)
                r->cancel();
            r->onChannelCreated(1, 50, 0, 7);
            if (created)
                r->cancel();
            QCOMPARE(calls, 0);
            for (int i = 1; i <= 2; ++i) {
                QTRY_COMPARE(g_perms.size(), i);
                r->onServerError(answerTo(g_perms.last().rc));
            }
            QTRY_COMPARE(calls, 1);
            QCOMPARE(g_created, QStringList{"A"});
            QCOMPARE(result.recreatedKeys, QStringList{"1"});
            QCOMPARE(result.permFailures, 0);
            QCOMPARE(result.failures, QStringList{"B (stopped)"});
        }
    }

    void cancelDuringAWaitSendsNothingMore()
    {
        // before the retry after a flood error, and in the pause after a channel that failed: each channel listed once
        enum Stop { DuringFlood, AfterFailure, PluginStops };
        for (const Stop stop : {DuringFlood, AfterFailure, PluginStops}) {
            const bool flood = stop == DuringFlood;
            FakeTs3 fake;
            ChannelRecreator::Result result;
            int calls = 0;
            QObject owner;
            auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A"), item(2, 0, "B")}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
            r->setFloodRetryMs(20);
            r->setRequestGapMs(20);
            r->start();
            r->onServerError(answerTo(g_createRc, flood ? ERROR_client_is_flooding : ERROR_channel_maxclients_reached));
            stop == PluginStops ? r->abandon() : r->cancel();
            QTRY_COMPARE(calls, 1);
            QCOMPARE(g_created, QStringList{"A"});
            QCOMPARE(result.failures, (QStringList{flood ? "A (stopped)" : "A (text)", "B (stopped)"}));
        }
    }

    void silentPermissionRequestCountsTheRest()
    {
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        for (unsigned id = 1; id <= 120; ++id)
            a.s.perms.append({id, 1, false, false});
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
        r->setAnswerTimeoutMs(50);
        r->start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        QTRY_COMPARE(calls, 1);
        QCOMPARE(result.permFailures, 120);
    }

    void disconnectDuringAFloodRetryIsReported()
    {
        // "A" waits for its flood retry when the connection is lost: it is listed as failed, like the ones after it
        FakeTs3 fake;
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A"), item(2, 0, "B")}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; },
                                       &owner);
        r->setFloodRetryMs(20);
        r->start();
        r->onServerError(answerTo(g_createRc, ERROR_client_is_flooding));
        g_status = STATUS_DISCONNECTED;
        QTRY_COMPARE(calls, 1);
        QCOMPARE(result.failures.size(), 2);
        QVERIFY(result.failures.first().startsWith("A ("));
        QVERIFY(result.failures.last().startsWith("B ("));
    }

    void otherServerDuringTheWaitGetsNothing()
    {
        // the tab reconnected to another server while "A" was waiting for its announcement: a channel with the same
        // name there is not the recreated one, and gets no permissions
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        a.s.perms.append({142, 5, false, false});
        ChannelRecreator::Result result;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a}, {}, [&](const ChannelRecreator::Result& res) { ++calls, result = res; }, &owner);
        r->setAnswerTimeoutMs(50);
        r->start();
        g_serverUid = QStringLiteral("S2");
        Plugin::instance().state().onConnectStatus(1, STATUS_CONNECTING);
        g_channels.insert(90, {0, "A"});
        QTRY_COMPARE(calls, 1);
        QVERIFY(g_perms.isEmpty());
        QVERIFY(result.oldToNew.isEmpty());
        QCOMPARE(result.failures.size(), 1);
    }

    void aRunLeavesMeWhereIWent()
    {
        // I join the first recreated channel while the rest is still being created: the end of the run must not drag me
        // back to where I was at its start (a recreated channel is never temporary, so TeamSpeak does not move me)
        FakeTs3 fake;
        g_channels.insert(5, {0, "Lobby"});
        g_myChannel = 5;
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A"), item(2, 0, "B")}, {}, [&](const ChannelRecreator::Result&) { ++calls; }, &owner);
        r->start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        g_myChannel = 50;
        g_channels.insert(51, {0, "B"});
        r->onChannelCreated(1, 51, 0, 7);
        QCOMPARE(calls, 1);
        QCOMPARE(g_moves, QList<uint64>{});
    }

    void floodProtectionPacesEveryRequest()
    {
        // the user's gap lies between any two requests: creating channels counts as much as their permissions
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        a.s.perms.append({142, 5, false, false});
        int calls = 0;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a, item(2, 0, "B"), item(3, 0, "C")}, {}, [&](const ChannelRecreator::Result&) { ++calls; }, &owner);
        r->setRequestGapMs(120);
        r->start();
        QCOMPARE(g_created, QStringList{"A"});
        QElapsedTimer t;
        t.start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        QVERIFY(g_perms.isEmpty());
        QTRY_COMPARE(g_perms.size(), 1);
        QVERIFY2(t.elapsed() >= 110, qPrintable(QString::number(t.elapsed())));
        t.start();
        r->onServerError(answerTo(g_perms.last().rc));
        QCOMPARE(g_created, QStringList{"A"});
        QTRY_COMPARE(g_created, (QStringList{"A", "B"}));
        QVERIFY2(t.elapsed() >= 110, qPrintable(QString::number(t.elapsed())));
        t.start();
        r->onServerError(answerTo(g_createRc, ERROR_parameter_invalid));  // refused: the next one waits as well
        QCOMPARE(g_created.size(), 2);
        QTRY_COMPARE(g_created, (QStringList{"A", "B", "C"}));
        QVERIFY2(t.elapsed() >= 110, qPrintable(QString::number(t.elapsed())));
        g_channels.insert(52, {0, "C"});
        r->onChannelCreated(1, 52, 0, 7);
        QCOMPARE(calls, 1);  // nothing follows: the run ends at once
    }

    void creationSlowsDownAfterAFloodError()
    {
        FakeTs3 fake;
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {item(1, 0, "A")}, {}, {}, &owner);
        r->setFloodRetryMs(1);
        r->start();
        QCOMPARE(r->requestGapMs(), 0);
        r->onServerError(answerTo(g_createRc, ERROR_client_is_flooding));
        QVERIFY2(r->requestGapMs() >= 250, qPrintable(QString::number(r->requestGapMs())));
    }

    void aFloodErrorNeverMakesItFasterThanTheSetting()
    {
        FakeTs3 fake;
        ChannelRecreator::Item a = item(1, 0, "A");
        a.s.perms.append({142, 5, false, false});
        QObject owner;
        auto* r = new ChannelRecreator(1, "S1", {a}, {}, {}, &owner);
        r->setFloodRetryMs(1);
        r->start();
        g_channels.insert(50, {0, "A"});
        r->onChannelCreated(1, 50, 0, 7);
        QTRY_COMPARE(g_perms.size(), 1);
        r->setRequestGapMs(5000);  // the longest gap of General Options
        r->onServerError(answerTo(g_perms.last().rc, ERROR_client_is_flooding));
        QCOMPARE(r->requestGapMs(), 5000);
    }
};
DOA_TEST(RecreatorTests)
#include "test_recreator.moc"
