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
#include "core/settings_store.h"
#include "modules/backup/channel_backup.h"
#include "ui/recreate_window.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>

#include <windows.h>

using namespace doa;

namespace {
// TeamSpeak faked for Channel Backup: my tabs (all on server "S1", client 100 + tab id), the channels that exist, the
// clients, and the requests that were sent (return code -> tab, channel).
struct Request {
    uint64 sch = 0, channel = 0;
    QByteArray rc;
};
int g_rc = 0;
QList<uint64> g_tabs;
QMap<uint64, QString> g_channels;       // id -> name (all top level, permanent)
QHash<uint64, QString> g_descriptions;  // what the server has
QHash<anyID, uint64> g_clients;         // other people: id -> channel (UID "U<id>=")
QList<Request> g_desc, g_perms;         // not answered yet
int g_permsAsked = 0;
int g_clientStringReads = 0;
unsigned g_createError = ERROR_ok;
QStringList g_created;
QSet<uint64> g_temporary;                 // channels that are not permanent
QByteArray g_addPermRc;                   // of the last "add permissions"
QList<QPair<uint64, QString>> g_printed;  // tab, text

char* heapCopy(const QByteArray& b)
{
    char* p = static_cast<char*>(std::malloc(static_cast<size_t>(b.size()) + 1));
    std::memcpy(p, b.constData(), static_cast<size_t>(b.size()) + 1);
    return p;
}
template <typename T>
T* heapList(const QList<T>& values)
{
    T* out = static_cast<T*>(std::malloc(sizeof(T) * (static_cast<size_t>(values.size()) + 1)));
    int i = 0;
    for (T v : values)
        out[i++] = v;
    out[i] = 0;
    return out;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
void fakeReturnCode(const char*, char* out, size_t max) { strncpy_s(out, max, ("rc" + QByteArray::number(++g_rc)).constData(), _TRUNCATE); }
unsigned fakeHandlers(uint64** out)
{
    *out = heapList(g_tabs);
    return ERROR_ok;
}
unsigned fakeStatus(uint64 sch, int* status)
{
    *status = g_tabs.contains(sch) ? STATUS_CONNECTION_ESTABLISHED : STATUS_DISCONNECTED;
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t, char** out)
{
    *out = heapCopy("S1");
    return ERROR_ok;
}
unsigned fakeServerInt(uint64, size_t, int* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeClientId(uint64 sch, anyID* id)
{
    *id = static_cast<anyID>(100 + sch);
    return ERROR_ok;
}
unsigned fakeClientList(uint64, anyID** out)
{
    *out = heapList(g_clients.keys());
    return ERROR_ok;
}
unsigned fakeChannelOfClient(uint64, anyID id, uint64* c)
{
    *c = g_clients.value(id);
    return ERROR_ok;
}
unsigned fakeClientString(uint64, anyID id, size_t flag, char** out)
{
    ++g_clientStringReads;
    *out = heapCopy(flag == CLIENT_UNIQUE_IDENTIFIER ? "U" + QByteArray::number(id) + "=" : QByteArray());
    return ERROR_ok;
}
unsigned fakeClientInt(uint64, anyID, size_t, int* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeClientU64(uint64, anyID, size_t, uint64* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeChannelList(uint64, uint64** out)
{
    *out = heapList(g_channels.keys());
    return ERROR_ok;
}
unsigned fakeChannelString(uint64, uint64 cid, size_t flag, char** out)
{
    if (!g_channels.contains(cid))
        return ERROR_channel_invalid_id;
    *out = heapCopy(flag == CHANNEL_NAME ? g_channels.value(cid).toUtf8() : flag == CHANNEL_DESCRIPTION ? g_descriptions.value(cid).toUtf8() : QByteArray());
    return ERROR_ok;
}
unsigned fakeChannelInt(uint64, uint64 cid, size_t flag, int* v)
{
    *v = flag == CHANNEL_FLAG_PERMANENT && !g_temporary.contains(cid) ? 1 : 0;
    return ERROR_ok;
}
unsigned fakeChannelU64(uint64, uint64, size_t, uint64* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeParent(uint64, uint64, uint64* parent)
{
    *parent = 0;
    return ERROR_ok;
}
unsigned fakeRequestDescription(uint64 sch, uint64 channel, const char* rc)
{
    g_desc.append({sch, channel, QByteArray(rc)});
    return ERROR_ok;
}
unsigned fakeRequestPerms(uint64 sch, uint64 channel, const char* rc)
{
    ++g_permsAsked;
    g_perms.append({sch, channel, QByteArray(rc)});
    return ERROR_ok;
}
unsigned fakeSetString(uint64, uint64, size_t flag, const char* v)
{
    if (flag != CHANNEL_NAME)
        return ERROR_ok;
    if (g_createError == ERROR_ok)
        g_created << QString::fromUtf8(v);
    return g_createError;
}
unsigned fakeSetInt(uint64, uint64, size_t, int) { return ERROR_ok; }
unsigned fakeSetU64(uint64, uint64, size_t, uint64) { return ERROR_ok; }
unsigned fakeFlush(uint64, uint64, const char*) { return ERROR_ok; }
unsigned fakeAddPerm(uint64, uint64, const unsigned*, const int*, int, const char* rc)
{
    g_addPermRc = rc;
    return ERROR_ok;
}
void fakePrint(uint64 sch, const char* text, PluginMessageTarget) { g_printed.append({sch, QString::fromUtf8(text)}); }

bool printedOn(uint64 sch, const QString& part)
{
    return std::any_of(g_printed.cbegin(), g_printed.cend(), [&](const QPair<uint64, QString>& p) { return p.first == sch && p.second.contains(part); });
}

struct Fixture {
    explicit Fixture(QList<uint64> tabs = {1})
    {
        g_tabs = tabs;
        g_channels = {{10, "Lobby"}, {11, "Room"}};
        g_descriptions.clear();
        g_clients.clear();
        g_desc.clear();
        g_perms.clear();
        g_permsAsked = 0;
        g_clientStringReads = 0;
        g_createError = ERROR_ok;
        g_created.clear();
        g_temporary.clear();
        g_printed.clear();
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.createReturnCode = fakeReturnCode;
        f.getServerConnectionHandlerList = fakeHandlers;
        f.getConnectionStatus = fakeStatus;
        f.getServerVariableAsString = fakeServerString;
        f.getServerVariableAsInt = fakeServerInt;
        f.getClientID = fakeClientId;
        f.getClientList = fakeClientList;
        f.getChannelOfClient = fakeChannelOfClient;
        f.getClientVariableAsString = fakeClientString;
        f.getClientVariableAsInt = fakeClientInt;
        f.getClientVariableAsUInt64 = fakeClientU64;
        f.getChannelList = fakeChannelList;
        f.getChannelVariableAsString = fakeChannelString;
        f.getChannelVariableAsInt = fakeChannelInt;
        f.getChannelVariableAsUInt64 = fakeChannelU64;
        f.getParentChannelOfChannel = fakeParent;
        f.requestChannelDescription = fakeRequestDescription;
        f.requestChannelPermList = fakeRequestPerms;
        f.setChannelVariableAsString = fakeSetString;
        f.setChannelVariableAsInt = fakeSetInt;
        f.setChannelVariableAsUInt64 = fakeSetU64;
        f.flushChannelCreation = fakeFlush;
        f.requestChannelAddPerm = fakeAddPerm;
        f.printMessage = fakePrint;
        Plugin::instance().setFunctions(f);
        for (uint64 sch : tabs)
            Plugin::instance().state().onConnectStatus(sch, STATUS_CONNECTING);  // nothing cached from an earlier test
        module = std::make_unique<ChannelBackupModule>();
        module->setDataDir(dir.path());
        module->setSaveDelayMs(100);
        module->init();
    }
    ~Fixture()
    {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName() == QLatin1String("doa_recreate_channels"))
                delete w;
        module->shutdown();
        module.reset();
        Plugin::instance().setFunctions(TS3Functions{});
    }
    QString file() const { return QDir(dir.path()).filePath("servers/" + SettingsStore::serverFileName("S1").chopped(5) + ".channels.json"); }

    QList<uint64> deletedInFile() const
    {
        QFile f(file());
        QList<uint64> ids;
        if (f.open(QIODevice::ReadOnly))
            for (const QJsonValue& v : QJsonDocument::fromJson(f.readAll()).object().value("deleted").toArray())
                ids << ChannelSnapshot::fromJson(v.toObject()).id;
        return ids;
    }

    // The server answers everything that was asked (permission lists with one permission, or with `permError`).
    void answer(unsigned permError = ERROR_ok)
    {
        while (!g_desc.isEmpty()) {
            const Request r = g_desc.takeFirst();
            module->onServerError({r.sch, ERROR_ok, "ok", QString::fromUtf8(r.rc), {}, 0});
        }
        while (!g_perms.isEmpty()) {
            const Request r = g_perms.takeFirst();
            if (permError != ERROR_ok) {
                module->onServerError({r.sch, permError, "insufficient client permissions", QString::fromUtf8(r.rc), {}, 0});
                continue;
            }
            module->onChannelPerm(r.sch, r.channel, 142, 5, false, false);
            module->onChannelPermListFinished(r.sch, r.channel);
            module->onServerError({r.sch, ERROR_ok, "ok", QString::fromUtf8(r.rc), {}, 0});
        }
    }
    // Both channels of the server were asked for and answered (also the ones a refresh asks again).
    bool pass(int channels, unsigned permError = ERROR_ok)
    {
        int seen = 0;
        for (QElapsedTimer t = started(); t.elapsed() < 5000 && seen < channels;) {
            QTest::qWait(20);
            seen += g_desc.size();
            answer(permError);
        }
        return seen >= channels;
    }
    static QElapsedTimer started()
    {
        QElapsedTimer t;
        t.start();
        return t;
    }

    QTemporaryDir dir;
    std::unique_ptr<ChannelBackupModule> module;
};

QWidget* window()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String("doa_recreate_channels"))
            return w;
    return nullptr;
}
QString status() { return window()->findChild<QLabel*>("status")->text(); }

QWidget* question()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String("doa_question") && w->isVisible())
            return w;
    return nullptr;
}
// Answers DOA's next question a moment after it opened (`look` runs first).
void answerQuestion(const QString& button, std::function<void()> look = {})
{
    auto* t = new QTimer(qApp);
    t->setInterval(20);
    QObject::connect(t, &QTimer::timeout, t, [t, button, look = std::move(look), seen = 0]() mutable {
        if (!question() || ++seen < 3)
            return;
        t->stop();
        t->deleteLater();
        if (look)
            look();
        question()->findChild<QPushButton*>(button)->click();
    });
    t->start();
}
}  // namespace

class ChannelBackupTests : public QObject {
    Q_OBJECT
  private slots:
    void refreshDoesNotHoldUpDeleteAll()
    {
        // every channel has a complete copy; the half-hourly refresh asks for them again: Delete All does not wait
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QCOMPARE(fx.module->pendingBackups(1), 0);
        fx.module->refreshCopies();
        QTRY_VERIFY(!g_desc.isEmpty());  // the refresh is on its way…
        QCOMPARE(fx.module->pendingBackups(1), 0);
        int runs = 0;
        fx.module->beforeDeleteAll(1, {10, 11}, [&](auto) { ++runs; return true; });
        QCOMPARE(runs, 1);  // …and nothing waits for it
        // a channel created meanwhile has no copy yet: that one counts, and it is asked for before the refresh goes on
        g_channels.insert(12, "New");
        fx.module->onChannelCreated(1, 12, 0, 5);
        QCOMPARE(fx.module->pendingBackups(1), 1);
    }

    void deleteAllKeepsWaitingWhenTheBackupTabCloses()
    {
        // two tabs on one server; the one that keeps the copy is closed during the wait: the other one makes its own pass
        Fixture fx({1, 2});
        fx.module->backupNow(1, 10);
        int runs = 0;
        fx.module->beforeDeleteAll(2, {10, 11}, [&](auto) { ++runs; return true; });
        g_tabs = {2};
        fx.module->onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
        g_desc.clear();
        g_perms.clear();
        QTest::qWait(800);
        QCOMPARE(runs, 0);
        QVERIFY(fx.pass(2));
        QTRY_COMPARE(runs, 1);
    }

    void deleteAllQuestionKeepsWhatItNeeds()
    {
        // the wait ran out and the question is open: the code that asked (and what it captured) must still be there when
        // the answer comes
        Fixture fx;
        fx.module->setDeleteAllWaitMs(0);
        fx.module->backupNow(1, 10);  // (never answered)
        int runs = 0;
        auto captured = std::make_shared<int>(1);
        const std::weak_ptr<int> alive = captured;
        bool asked = false, wasAlive = false;
        answerQuestion("yes", [&] {
            asked = true;
            wasAlive = !alive.expired();
        });
        fx.module->beforeDeleteAll(1, {10, 11}, [&runs, captured](auto) { ++runs; return true; });
        captured.reset();
        QTRY_VERIFY(asked);
        QVERIFY(wasAlive);
        QTRY_COMPARE(runs, 1);
        QTRY_VERIFY(alive.expired());  // and nothing of it stays behind afterwards
    }

    void deleteAllWithoutABackupAsksFirst()
    {
        // no tab keeps a copy of this server at the moment: nothing could be recreated, so it is not deleted silently
        Fixture fx({1, 2});
        int runs = 0;
        QString asked;
        answerQuestion("no", [&] { asked = question()->findChild<QLabel*>("text")->text(); });
        fx.module->beforeDeleteAll(2, {10, 11}, [&](auto) { ++runs; return true; });  // (tab 1 is the one that will keep it)
        QCOMPARE(runs, 0);
        QVERIFY2(asked.contains("could not be recreated"), qPrintable(asked));
        QVERIFY(printedOn(2, "cancelled; nothing was deleted"));
        answerQuestion("yes");
        fx.module->beforeDeleteAll(2, {10, 11}, [&](auto) { ++runs; return true; });
        QCOMPARE(runs, 1);
        QVERIFY(!printedOn(2, "A copy of every channel is kept"));
    }

    void deleteAllAsksWhenPermissionsCannotBeRead()
    {
        // I may delete channels but not read their permissions: they could be recreated only with the default ones
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2, ERROR_permissions_client_insufficient));
        QCOMPARE(fx.module->pendingBackups(1), 0);  // nothing to wait for
        int runs = 0;
        QString asked;
        answerQuestion("no", [&] { asked = question()->findChild<QLabel*>("text")->text(); });
        fx.module->beforeDeleteAll(1, {10, 11}, [&](auto) { ++runs; return true; });
        QCOMPARE(runs, 0);
        QVERIFY2(asked.contains("2 channels"), qPrintable(asked));
        answerQuestion("yes");
        fx.module->beforeDeleteAll(1, {10, 11}, [&](auto) { ++runs; return true; });
        QCOMPARE(runs, 1);
        QVERIFY(!printedOn(1, "A copy of every channel is kept"));
    }

    void deleteAllSaysThatACopyIsOld()
    {
        // read completely once, and since then I may not read the permissions (or the descriptions) any more
        for (const bool perms : {true, false}) {
            Fixture fx;
            fx.module->backupNow(1, 10);
            QVERIFY(fx.pass(2));
            fx.module->refreshCopies();
            for (int seen = 0; seen < 2;) {
                QTest::qWait(20);
                seen += g_desc.size();
                if (!perms) {
                    for (const Request& r : std::as_const(g_desc))
                        fx.module->onServerError({r.sch, ERROR_permissions_client_insufficient, "insufficient client permissions", QString::fromUtf8(r.rc), {}, 0});
                    g_desc.clear();
                }
                fx.answer(perms ? ERROR_permissions_client_insufficient : ERROR_ok);
            }
            QCOMPARE(fx.module->pendingBackups(1), 0);
            int runs = 0;
            QString asked;
            answerQuestion("yes", [&] { asked = question()->findChild<QLabel*>("text")->text(); });
            fx.module->beforeDeleteAll(1, {10, 11}, [&](auto) { ++runs; return true; });
            QVERIFY2(asked.contains("2 channels could not be read again"), qPrintable(asked));
            QCOMPARE(runs, 1);
            QVERIFY(!printedOn(1, "A copy of every channel is kept"));
        }
    }

    void deleteAllLastsUntilItsEnd()
    {
        // many refused channels in a row (or a long gap of Flood Protection): the ones after them belong to the run too
        Fixture fx;
        fx.module->setBatchWindowMs(50);
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        std::function<void()> over;
        fx.module->beforeDeleteAll(1, {10, 11}, [&](std::function<void()> done) {
            over = done;
            return true;
        });
        QTest::qWait(120);
        g_channels.remove(10);
        fx.module->onChannelDeleted(1, 10, 101, "Me");
        QVERIFY(!fx.module->deleted("S1").last().batch.isEmpty());
        over();
        QTest::qWait(120);
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 101, "Me");  // by hand, later
        QCOMPARE(fx.module->deleted("S1").last().id, uint64(11));
        QVERIFY(fx.module->deleted("S1").last().batch.isEmpty());
    }

    void twoProcessesKeepEachOthersDeletions()
    {
        // TeamSpeak started twice, both know this server: what one of them kept, the other one must not write away
        Fixture fx;
        for (uint64 id : {12, 13, 14})
            g_channels.insert(id, "C" + QString::number(id));
        ChannelBackupModule& a = *fx.module;
        ChannelBackupModule b;
        const auto open = [&](ChannelBackupModule& m) {
            m.setDataDir(fx.dir.path());
            m.setSaveDelayMs(100);
            m.init();
            m.backupNow(1, 10);
        };
        const auto inFile = [&] { return fx.deletedInFile(); };
        a.backupNow(1, 10);
        open(b);
        a.onChannelDeleted(1, 11, 5, "Admin");
        QTRY_COMPARE(inFile(), QList<uint64>{11});
        b.onChannelDeleted(1, 10, 5, "Admin");  // (it did not notice the other one)
        QTRY_COMPARE(inFile(), (QList<uint64>{11, 10}));
        QCOMPARE(a.deleted("S1").size(), 2);  // shown in the first one's window too
        // removed there: it does not come back with the next change here
        a.removeDeleted("S1", {ChannelBackupModule::key(a.deleted("S1").first())});
        QTRY_COMPARE(inFile(), QList<uint64>{10});
        b.onChannelDeleted(1, 12, 5, "Admin");
        QTRY_COMPARE(inFile(), (QList<uint64>{10, 12}));
        // Delete All Channels in the first one, seen by both: one entry each, and they stay undoable
        fx.answer();
        QTRY_VERIFY((fx.answer(), a.pendingBackups(1) == 0));
        a.beforeDeleteAll(1, {13, 14}, [](auto) { return true; });
        for (uint64 id : {13, 14}) {
            a.onChannelDeleted(1, id, 101, "Me");
            b.onChannelDeleted(1, id, 5, "Me");
        }
        QTRY_COMPARE(inFile(), (QList<uint64>{10, 12, 13, 14}));
        QTest::qWait(300);  // both have written
        ChannelBackupModule c;
        c.setDataDir(fx.dir.path());
        const QList<ChannelSnapshot> all = c.deleted("S1");
        QCOMPARE(all.size(), 4);
        QVERIFY(!all.at(2).batch.isEmpty());
        QCOMPARE(all.at(3).batch, all.at(2).batch);
        b.shutdown();
    }

    void twoProcessesAndOneDeletion()
    {
        // both saw the same channel go. What an open window of the second one shows stays valid after the first one saved,
        // and what the second one recreated or removed before its own first save does not come back.
        enum What { Nothing, Remove, Recreate };
        for (const What what : {Nothing, Remove, Recreate}) {
            Fixture fx;
            ChannelBackupModule& a = *fx.module;
            ChannelBackupModule b;
            b.setDataDir(fx.dir.path());
            b.setSaveDelayMs(1500);
            b.init();
            a.backupNow(1, 10);
            b.backupNow(1, 10);
            g_channels.remove(11);
            a.onChannelDeleted(1, 11, 5, "Admin");
            QTest::qWait(5);
            b.onChannelDeleted(1, 11, 5, "Admin");
            QCOMPARE(b.deleted("S1").size(), 1);
            const QString key = ChannelBackupModule::key(b.deleted("S1").first());
            if (what == Remove)
                b.removeDeleted("S1", {key});
            if (what == Recreate) {
                QVERIFY(b.recreate(1, {key}, false));
                QTRY_COMPARE(g_created.size(), 1);
                g_channels.insert(50, "Room");
                b.onChannelCreated(1, 50, 0, 101);
                QTRY_VERIFY(!b.recreating());
            }
            QTRY_COMPARE(fx.deletedInFile(), QList<uint64>{11});  // the first one saved
            if (what == Nothing) {
                QCOMPARE(ChannelBackupModule::key(b.deleted("S1").first()), key);
            } else {
                QVERIFY2(b.deleted("S1").isEmpty(), what == Remove ? "removed" : "recreated");
                QTRY_VERIFY(fx.deletedInFile().isEmpty());
                QVERIFY(a.deleted("S1").isEmpty());
            }
            b.shutdown();
        }
    }

    void backupFileSpoiltMeanwhile()
    {
        // damaged or emptied by another program while TeamSpeak runs: what this session knows is written again
        for (const QByteArray content : {"{ broken", "", "{}"}) {
            Fixture fx;
            fx.module->backupNow(1, 10);
            QVERIFY(fx.pass(2));
            fx.module->onChannelDeleted(1, 11, 5, "Admin");
            QTRY_COMPARE(fx.deletedInFile(), QList<uint64>{11});
            QFile f(fx.file());
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(content);
            f.close();
            fx.module->onChannelDeleted(1, 10, 5, "Admin");
            QTRY_COMPARE(fx.deletedInFile(), (QList<uint64>{11, 10}));
            const bool damaged = content == "{ broken";
            QCOMPARE(QDir(fx.dir.filePath("servers")).entryList({"*.corrupt-*"}, QDir::Files).size(), damaged ? 1 : 0);  // it is kept
            QTRY_COMPARE(printedOn(1, "was damaged while TeamSpeak was running"), damaged);
        }
    }

    void removedFromTheListForGood()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        fx.module->onChannelDeleted(1, 10, 5, "Admin");
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        RecreateWindow::open(1);
        auto* tree = window()->findChild<QTreeWidget*>("channels");
        QCOMPARE(tree->topLevelItem(0)->text(1), QString("Room"));  // the newest first
        tree->topLevelItem(0)->setSelected(true);
        answerQuestion("no");
        window()->findChild<QPushButton*>("remove")->click();
        QCOMPARE(tree->topLevelItemCount(), 2);
        answerQuestion("yes");
        window()->findChild<QPushButton*>("remove")->click();
        QCOMPARE(tree->topLevelItemCount(), 1);
        fx.module->shutdown();
        ChannelBackupModule again;
        again.setDataDir(fx.dir.path());
        QCOMPARE(again.deleted("S1").size(), 1);
        QCOMPARE(again.deleted("S1").first().name, QString("Lobby"));
    }

    void onlyCreatedChannelsAreCalledSemiPermanent()
    {
        Fixture fx;
        g_temporary = {11};
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        g_channels.remove(11);
        const QStringList keys{ChannelBackupModule::key(fx.module->deleted("S1").first())};
        g_createError = ERROR_permissions_client_insufficient;
        QVERIFY(fx.module->recreate(1, keys, false));
        QTRY_VERIFY(printedOn(1, "Could not recreate: Room"));
        QVERIFY(!printedOn(1, "semi-permanent"));
        g_createError = ERROR_ok;
        QTRY_VERIFY(!fx.module->recreating());
        QVERIFY(fx.module->recreate(1, keys, false));
        QTRY_COMPARE(g_created.size(), 1);
        g_channels.insert(50, "Room");
        fx.module->onChannelCreated(1, 50, 0, 101);
        fx.module->onServerError({1, ERROR_ok, "ok", QString::fromUtf8(g_addPermRc), {}, 0});
        QVERIFY(printedOn(1, "Created as semi-permanent (they were temporary): Room."));
    }

    void enterRecreatesTheSelectedChannel()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        RecreateWindow::open(1);
        auto* tree = window()->findChild<QTreeWidget*>("channels");
        tree->setCurrentItem(tree->topLevelItem(0));
        QTest::keyClick(tree, Qt::Key_Return);
        QTRY_COMPARE(g_created.size(), 1);
    }

    void disabledModuleIsNotOffered()
    {
        // CrashGuard disabled the module: it hears of no deletion any more, so nobody may count on its copies
        Fixture fx;
        QCOMPARE(ChannelBackupModule::instance(), fx.module.get());
        fx.module->setDisabledByGuard("test");
        QVERIFY(!ChannelBackupModule::instance());
    }

    void waitForTheBackupEndsWhenTheModuleIsDisabled()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);  // (never answered)
        auto captured = std::make_shared<int>(1);
        const std::weak_ptr<int> alive = captured;
        int runs = 0;
        fx.module->beforeDeleteAll(1, {10, 11}, [&runs, captured](auto) { ++runs; return true; });
        captured.reset();
        fx.module->setDisabledByGuard("test");
        QTRY_VERIFY(printedOn(1, "cancelled; nothing was deleted"));
        QCOMPARE(runs, 0);
        QTRY_VERIFY(alive.expired());  // the place of the mass action is free again
    }

    void damagedBackupFileIsKept()
    {
        // the file cannot be read: what it holds must never be replaced by an empty list
        Fixture fx;
        QVERIFY(QDir(fx.dir.path()).mkpath("servers"));
        const QByteArray content = "{\"server\":\"S1\",\"deleted\":[{\"id\":\"7\",";
        QFile f(fx.file());
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(content);
        f.close();
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        QCOMPARE(fx.module->deleted("S1").size(), 1);  // works in this session
        fx.module->shutdown();                         // (saves everything)
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), content);
        f.close();
        QTRY_VERIFY(printedOn(1, "could not be read"));  // and the user is told
    }

    void unchangedRefreshDoesNotRewriteTheFile()
    {
        Fixture fx;
        fx.module->setSaveDelayMs(1500);  // (one file with everything, not one from the middle of the first pass)
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QTRY_VERIFY(QFile::exists(fx.file()));
        QVERIFY(QFile::remove(fx.file()));
        // the same answers again: nothing to write
        fx.module->refreshCopies();
        QVERIFY(fx.pass(2));
        fx.module->onChannelMoved(1, 10, 0);
        fx.module->onChannelEdited(1, 10);
        QVERIFY(fx.pass(1));
        QTest::qWait(1200);  // (the tree refresh after the move)
        fx.module->shutdown();
        QVERIFY(!QFile::exists(fx.file()));
    }

    void changedDescriptionIsWritten()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QTRY_VERIFY(QFile::exists(fx.file()));
        QVERIFY(QFile::remove(fx.file()));
        g_descriptions[10] = "new text";
        fx.module->refreshCopies();
        QVERIFY(fx.pass(2));
        fx.module->shutdown();
        QFile f(fx.file());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("new text"));
    }

    void aBotThatRenamesAChannelDoesNotRewriteTheFileEachTime()
    {
        // a clock or a user counter in a channel name: the whole file again every few seconds, all day
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QTRY_VERIFY(QFile::exists(fx.file()));
        QTest::qWait(300);
        QVERIFY(QFile::remove(fx.file()));
        for (const char* name : {"Clock 12:01", "Clock 12:02"}) {
            g_channels[10] = name;
            fx.module->onChannelEdited(1, 10);
            QVERIFY(fx.pass(1));
            QTest::qWait(300);
            QVERIFY(!QFile::exists(fx.file()));  // (at most once a minute)
        }
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        QTRY_VERIFY(QFile::exists(fx.file()));  // a deleted channel is written at once, with everything else
        QFile f(fx.file());
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(f.readAll().contains("Clock 12:02"));
    }

    void siblingsComeBackInTheirOrder()
    {
        // Lobby was deleted first; Room was the first channel then, and was deleted later: Lobby goes above it again
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        for (uint64 id : {10, 11}) {
            g_channels.remove(id);
            fx.module->onChannelDeleted(1, id, 5, "Admin");
        }
        QStringList keys;
        for (const ChannelSnapshot& c : fx.module->deleted("S1"))
            keys << ChannelBackupModule::key(c);
        QVERIFY(fx.module->recreate(1, keys, false));
        QTRY_COMPARE(g_created, QStringList{"Room"});
        g_channels.insert(50, "Room");
        fx.module->onChannelCreated(1, 50, 0, 101);
        fx.module->onServerError({1, ERROR_ok, "ok", QString::fromUtf8(g_addPermRc), {}, 0});
        QTRY_COMPARE(g_created, (QStringList{"Room", "Lobby"}));  // each is created as the first: the last one ends on top
    }

    void refusedDescriptionIsMentioned()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        for (int seen = 0; seen < 2;) {
            QTest::qWait(20);
            for (const Request& r : std::as_const(g_desc))
                fx.module->onServerError({r.sch, ERROR_permissions_client_insufficient, "insufficient client permissions", QString::fromUtf8(r.rc), {}, 0});
            seen += g_desc.size();
            g_desc.clear();
            fx.answer();
        }
        QCOMPARE(g_printed.size(), 2);  // nothing about the channel nobody asked about
        QVERIFY(printedOn(1, "Could not read the description of Lobby: insufficient client permissions"));
        QVERIFY(printedOn(1, "Channel Lobby was backed up (1 permission)"));
    }

    void anotherTabTakesOverFromOneThatNeverStarted()
    {
        // tab 2 left the backup to tab 1, which closes before it began
        Fixture fx({1, 2});
        for (QTimer* t : fx.module->findChildren<QTimer*>())
            t->stop();  // (the one for tabs that are connected when the plugin starts)
        fx.module->onConnectStatusChange(2, STATUS_CONNECTION_ESTABLISHED, 0);
        QTest::qWait(1700);
        QVERIFY(g_desc.isEmpty());
        g_tabs = {2};
        fx.module->onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
        QTRY_VERIFY(!g_desc.isEmpty());
        QCOMPARE(g_desc.first().sch, uint64(2));
    }

    void nothingIsMissedWhileAnotherTabTakesOver()
    {
        Fixture fx({1, 2});
        for (QTimer* t : fx.module->findChildren<QTimer*>())
            t->stop();  // (as above)
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        fx.module->onConnectStatusChange(2, STATUS_CONNECTION_ESTABLISHED, 0);
        QTest::qWait(1700);
        g_tabs = {2};
        fx.module->onConnectStatusChange(1, STATUS_DISCONNECTED, 0);
        QTest::qWait(50);
        g_channels.remove(11);
        fx.module->onChannelDeleted(2, 11, 5, "Admin");
        QCOMPARE(fx.module->deleted("S1").size(), 1);
    }

    void ordinaryChangesDoNotHurryAFailingWrite()
    {
        // the file cannot be written for long: the tries get rarer, however much happens on the server
        Fixture fx;
        for (QTimer* t : fx.module->findChildren<QTimer*>())
            t->stop();  // (the longest one left is then the next try)
        QVERIFY(QDir().mkpath(QFileInfo(fx.file()).absolutePath()));
        QFile old(fx.file());
        QVERIFY(old.open(QIODevice::WriteOnly) && old.write("{}") == 2);
        old.close();
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(fx.file()).utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        const auto wait = [&] {
            int longest = 0;
            for (const QTimer* t : fx.module->findChildren<QTimer*>())
                if (t->isSingleShot() && t->isActive())
                    longest = std::max(longest, t->interval());
            return longest;
        };
        QTRY_VERIFY(wait() >= 400);
        const int before = wait();
        g_channels[10] = "Lobby 2";
        fx.module->onChannelEdited(1, 10);
        QCOMPARE(wait(), before);
        CloseHandle(held);
    }

    void refusedWriteIsTriedAgain()
    {
        // a virus scanner holds the file at the moment a deleted channel is to be kept, and nothing else changes later
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QTRY_VERIFY(QFile::exists(fx.file()));
        QTest::qWait(300);
        const auto content = [&] {
            QFile f(fx.file());
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        QVERIFY(content().contains("\"deleted\":[]"));
        HANDLE held = CreateFileW(reinterpret_cast<const wchar_t*>(QDir::toNativeSeparators(fx.file()).utf16()), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        QVERIFY(held != INVALID_HANDLE_VALUE);
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        QTest::qWait(250);
        CloseHandle(held);
        QVERIFY(content().contains("\"deleted\":[]"));
        QTRY_VERIFY(!content().contains("\"deleted\":[]"));
    }

    void permissionsAreAskedAgainAtTheNextRefresh()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2, ERROR_permissions_client_insufficient));
        QTRY_COMPARE(fx.module->pendingBackups(1), 0);
        // refused: not asked for any more…
        const int asked = g_permsAsked;
        fx.module->onChannelEdited(1, 10);
        QVERIFY(fx.pass(1));
        QCOMPARE(g_permsAsked, asked);
        // …until the next refresh (the permission may have been given meanwhile)
        fx.module->refreshCopies();
        QVERIFY(fx.pass(2));
        QVERIFY(g_permsAsked > asked);
    }

    void backupNowReportsToTheTabThatAsked()
    {
        // two tabs on one server: the first keeps the copy, the second asked
        Fixture fx({1, 2});
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        QVERIFY(printedOn(1, "Channel Lobby was backed up (1 permission)"));
        g_printed.clear();
        fx.module->backupNow(2, 11);
        QVERIFY(fx.pass(1));
        QCOMPARE(g_printed.size(), 1);
        QVERIFY(printedOn(2, "Channel Room was backed up (1 permission)"));
        QVERIFY(!printedOn(1, "was backed up"));
    }

    void backupNowSaysWhenTheServerDoesNotAnswer()
    {
        Fixture fx;
        fx.module->setAnswerTimeoutMs(50);
        fx.module->backupNow(1, 11);
        QTRY_VERIFY(printedOn(1, "Channel Room could not be backed up"));
        g_printed.clear();
        // a later pass that succeeds says nothing about that old request
        fx.module->setAnswerTimeoutMs(10000);
        g_desc.clear();
        g_perms.clear();
        fx.module->refreshCopies();
        QVERIFY(fx.pass(2));
        QVERIFY(!printedOn(1, "was backed up"));
    }

    void movesAndDeletionsReadOnlyWhatTheyNeed()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        for (anyID id = 1; id <= 50; ++id)
            g_clients.insert(id, 10);
        g_clients.insert(60, 11);
        g_clientStringReads = 0;
        ClientMoveEvent ev;
        ev.sch = 1;
        ev.clientId = 3;
        ev.oldChannel = 11;
        ev.newChannel = 10;
        fx.module->onClientMove(ev);
        QVERIFY2(g_clientStringReads <= 1, qPrintable(QString::number(g_clientStringReads)));
        // 51 clients on the server, one in the deleted channel, one just left it
        g_clientStringReads = 0;
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        QCOMPARE(fx.module->deleted("S1").first().occupants, (QStringList{"U3=", "U60="}));
        QVERIFY2(g_clientStringReads <= 5, qPrintable(QString::number(g_clientStringReads)));
    }

    void channelRecreatedOnASecondTabIsBackedUpAgain()
    {
        Fixture fx({1, 2});
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        const QStringList keys{ChannelBackupModule::key(fx.module->deleted("S1").first())};
        QVERIFY(fx.module->recreate(2, keys, false));
        QTRY_COMPARE(g_created.size(), 1);
        QCOMPARE(g_created.first(), QString("Room"));
        g_channels.insert(50, "Room");
        fx.module->onChannelCreated(2, 50, 0, 102);  // announced on the tab that created it
        fx.module->onServerError({2, ERROR_ok, "ok", QString::fromUtf8(g_addPermRc), {}, 0});  // its permissions are set
        QVERIFY(!fx.module->recreating());
        QTRY_VERIFY(std::any_of(g_desc.cbegin(), g_desc.cend(), [](const Request& r) { return r.sch == 1 && r.channel == 50; }));
    }

    void recreateWindowLeavesRecreatingWhenEverythingFailsAtOnce()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        RecreateWindow::open(1);
        QVERIFY(window());
        auto* tree = window()->findChild<QTreeWidget*>("channels");
        auto* button = window()->findChild<QPushButton*>("recreate");
        tree->topLevelItem(0)->setSelected(true);
        g_createError = ERROR_parameter_invalid;  // refused by TeamSpeak itself: the run is over inside start()
        button->click();
        QVERIFY(!button->isEnabled());  // a second click would start nothing
        QVERIFY(status().startsWith("Recreating"));
        QTRY_VERIFY(printedOn(1, "Could not recreate"));
        QTRY_VERIFY(button->isEnabled());
        QVERIFY2(!status().startsWith("Recreating"), qPrintable(status()));
        QCOMPARE(tree->selectedItems().size(), 1);  // the list was filled again: the selection stays
    }

    void recreateWindowKeepsTheSelectionWhenAnotherChannelIsDeleted()
    {
        Fixture fx;
        fx.module->backupNow(1, 10);
        QVERIFY(fx.pass(2));
        g_channels.remove(11);
        fx.module->onChannelDeleted(1, 11, 5, "Admin");
        RecreateWindow::open(1);
        auto* tree = window()->findChild<QTreeWidget*>("channels");
        tree->topLevelItem(0)->setSelected(true);
        g_channels.remove(10);
        fx.module->onChannelDeleted(1, 10, 5, "Admin");
        QCOMPARE(tree->topLevelItemCount(), 2);
        QCOMPARE(tree->selectedItems().size(), 1);
        QCOMPARE(tree->selectedItems().first()->text(1), QString("Room"));
    }
};
DOA_TEST(ChannelBackupTests)
#include "test_channel_backup.moc"
