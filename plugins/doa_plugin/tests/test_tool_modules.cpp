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

#include "fake_server.h"

#include "core/plugin.h"
#include "core/recent_clients.h"
#include "core/server_state.h"
#include "modules/tools/ban_manager.h"
#include "modules/tools/copy_tools.h"
#include "modules/tools/multi_move.h"
#include "modules/tools/offline_message.h"
#include "ui/find_client_window.h"

#include <QApplication>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTimer>
#include <QTreeView>
#include <QTreeWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>

using namespace doa;

namespace {
// TeamSpeak faked for the small tool modules: my tabs (all on one server), the clients there (me included).
struct Client {
    QString nickname, uid;
    uint64 channel = 1;
};
const char* const kServer = "ToolModulesServer=";
QMap<uint64, anyID> g_tabs;      // connected tab -> my client id there
QMap<anyID, Client> g_clients;
int g_clientReads = 0;
QStringList g_printed;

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
unsigned fakeHandlers(uint64** out)
{
    *out = heapList(g_tabs.keys());
    return ERROR_ok;
}
unsigned fakeStatus(uint64 sch, int* status)
{
    *status = g_tabs.contains(sch) ? STATUS_CONNECTION_ESTABLISHED : STATUS_DISCONNECTED;
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t flag, char** out)
{
    *out = heapCopy(flag == VIRTUALSERVER_UNIQUE_IDENTIFIER ? kServer : "Server");
    return ERROR_ok;
}
unsigned fakeClientId(uint64 sch, anyID* id)
{
    *id = g_tabs.value(sch);
    return ERROR_ok;
}
unsigned fakeClientList(uint64, anyID** out)
{
    *out = heapList(g_clients.keys());
    return ERROR_ok;
}
unsigned fakeChannelOfClient(uint64, anyID id, uint64* c)
{
    ++g_clientReads;
    *c = g_clients.value(id).channel;
    return ERROR_ok;
}
unsigned fakeClientString(uint64, anyID id, size_t flag, char** out)
{
    ++g_clientReads;
    if (!g_clients.contains(id))
        return ERROR_client_invalid_id;
    const Client c = g_clients.value(id);
    *out = heapCopy(flag == CLIENT_NICKNAME ? c.nickname.toUtf8() : flag == CLIENT_UNIQUE_IDENTIFIER ? c.uid.toUtf8() : QByteArray());
    return ERROR_ok;
}
unsigned fakeClientInt(uint64, anyID, size_t, int* v)
{
    ++g_clientReads;
    *v = 0;
    return ERROR_ok;
}
unsigned fakeClientU64(uint64, anyID, size_t, uint64* v)
{
    ++g_clientReads;
    *v = 0;
    return ERROR_ok;
}
unsigned fakeConnectionString(uint64, anyID id, size_t, char** out)
{
    *out = heapCopy("10.0.0." + QByteArray::number(id));
    return ERROR_ok;
}
unsigned fakeChannelString(uint64, uint64 cid, size_t flag, char** out)
{
    *out = heapCopy(flag == CHANNEL_NAME ? "Channel " + QByteArray::number(cid) : QByteArray());
    return ERROR_ok;
}
unsigned fakeChannelInt(uint64, uint64, size_t, int* v)
{
    *v = 0;
    return ERROR_ok;
}
unsigned fakeParent(uint64, uint64, uint64* p)
{
    *p = 0;
    return ERROR_ok;
}
uint64 fakeCurrentTab() { return 1; }
unsigned fakeRequestDescription(uint64, uint64, const char*) { return ERROR_ok; }
void fakePrint(uint64, const char* text, PluginMessageTarget) { g_printed << QString::fromUtf8(text); }

struct FakeTs3 {
    FakeTs3()
    {
        g_tabs = {{1, 11}};
        g_clients = {{11, {"Me", "ME1="}}, {20, {"Alice", "ALICE="}}, {21, {"Bob", "BOB="}}};
        g_clientReads = 0;
        g_printed.clear();
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.getServerConnectionHandlerList = fakeHandlers;
        f.getConnectionStatus = fakeStatus;
        f.getServerVariableAsString = fakeServerString;
        f.getClientID = fakeClientId;
        f.getClientList = fakeClientList;
        f.getChannelOfClient = fakeChannelOfClient;
        f.getClientVariableAsString = fakeClientString;
        f.getClientVariableAsInt = fakeClientInt;
        f.getClientVariableAsUInt64 = fakeClientU64;
        f.getConnectionVariableAsString = fakeConnectionString;
        f.getChannelVariableAsString = fakeChannelString;
        f.getChannelVariableAsInt = fakeChannelInt;
        f.getParentChannelOfChannel = fakeParent;
        f.requestChannelDescription = fakeRequestDescription;
        f.createReturnCode = [](const char*, char* out, size_t max) { strncpy_s(out, max, "rc", _TRUNCATE); };
        f.getCurrentServerConnectionHandlerID = fakeCurrentTab;
        f.printMessage = fakePrint;
        Plugin::instance().setFunctions(f);
        for (uint64 sch : {1, 2})
            Plugin::instance().state().onConnectStatus(sch, STATUS_CONNECTING);  // nothing cached from an earlier test
    }
    ~FakeTs3()
    {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName().startsWith(QLatin1String("doa_")))
                delete w;
        Plugin::instance().setFunctions(TS3Functions{});
    }
};

QWidget* topLevel(const QString& name)
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == name)
            return w;
    return nullptr;
}

ClientMoveEvent move(uint64 sch, anyID client, uint64 from, uint64 to)
{
    ClientMoveEvent ev;
    ev.sch = sch;
    ev.clientId = client;
    ev.oldChannel = from;
    ev.newChannel = to;
    return ev;
}

void runItem(Module& m, const QString& text, uint64 sch, uint64 id)
{
    for (const MenuItemSpec& s : m.menuItems())
        if (s.text == text)
            s.handler(sch, id);
}
}  // namespace

class ToolModuleTests : public QObject {
    Q_OBJECT
  private slots:
    void banHistoryNeverListsMyOtherTab()
    {
        // my second tab (another identity) joins the server, as the first tab sees it, and leaves again
        FakeTs3 fake;
        BanManagerModule m;
        m.onConnectStatusChange(1, STATUS_CONNECTION_ESTABLISHED, 0);
        g_clients.insert(12, {"Me too", "ME2="});
        m.onClientMove(move(1, 12, 0, 1));  // announced before that tab is fully connected
        g_tabs.insert(2, 12);
        m.onConnectStatusChange(2, STATUS_CONNECTION_ESTABLISHED, 0);
        m.onClientMove(move(1, 20, 0, 1));
        // both leave; TeamSpeak knows neither them nor my closed tab any more
        g_tabs.remove(2);
        g_clients.remove(12);
        g_clients.remove(20);
        m.onConnectStatusChange(2, STATUS_DISCONNECTED, 0);
        m.onClientMove(move(1, 12, 1, 0));
        m.onClientMove(move(1, 20, 1, 0));
        QStringList names;
        for (const RecentClient& c : RecentClients::instance().list(kServer))
            names << c.nickname;
        QCOMPARE(names, QStringList{"Alice"});
        QCOMPARE(RecentClients::instance().list(kServer).first().ip, QString("10.0.0.20"));
    }

    void banHistoryNamesWhoReallyLeft()
    {
        // Alice goes into a channel I do not see and leaves the server there; TeamSpeak gives her client ID to Berta
        FakeTs3 fake;
        BanManagerModule m;
        m.onClientMove(move(1, 20, 0, 1));
        ClientMoveEvent away = move(1, 20, 1, 9);
        away.visibility = LEAVE_VISIBILITY;
        m.onClientMove(away);
        g_clients[20] = {"Berta", "BERTA="};
        ClientMoveEvent back = move(1, 20, 9, 1);
        back.visibility = ENTER_VISIBILITY;
        m.onClientMove(back);
        g_clients.remove(20);
        m.onClientMove(move(1, 20, 1, 0));
        const RecentClient last = RecentClients::instance().list(kServer).value(0);
        QCOMPARE(last.nickname, QString("Berta"));
        QCOMPARE(last.uid, QString("BERTA="));  // a ban made from the list hits her, not Alice
    }

    void findClientListsEveryoneOnceAndNeverMe()
    {
        FakeTs3 fake;
        g_tabs = {{1, 11}, {2, 12}};  // two of my tabs on one server
        g_clients.insert(12, {"Alice's friend (me)", "ME2="});
        FindClientWindow::open();
        QWidget* w = topLevel("doa_find_client");
        QVERIFY(w);
        QCOMPARE(w->findChild<QLabel*>("status")->textFormat(), Qt::PlainText);  // it shows names from the server
        w->findChild<QLineEdit*>("query")->setText("alice");
        auto* tree = w->findChild<QTreeWidget*>("results");
        QTRY_COMPARE(tree->topLevelItemCount(), 2);
        QTreeWidgetItem* online = tree->topLevelItem(0);
        QCOMPARE(online->text(0), QString("Online (1)"));
        QCOMPARE(online->child(0)->text(0), QString("Alice"));
        QCOMPARE(online->child(0)->text(2), QString("Channel 1"));
    }

    void findClientShowsItsWholeColumnTitles()
    {
        // "Channel / Last seen" was cut off in most languages until the first search
        FakeTs3 fake;
        const QFont before = qApp->font();
        QFont wide = before;
        wide.setPixelSize(40);
        qApp->setFont(wide);
        FindClientWindow::open();
        qApp->setFont(before);
        QHeaderView* header = topLevel("doa_find_client")->findChild<QTreeWidget*>("results")->header();
        for (int c = 0; c < header->count(); ++c)
            QVERIFY2(header->sectionSize(c) >= header->sectionSizeHint(c), qPrintable(QString::number(c)));
    }

    void findClientReadsOnlyWhatItShows()
    {
        // 200 people online: a search reads a few variables of each, not the whole client (about ten)
        FakeTs3 fake;
        for (anyID id = 100; id < 300; ++id)
            g_clients.insert(id, {"P" + QString::number(id), "U" + QString::number(id)});
        FindClientWindow::open();
        QWidget* w = topLevel("doa_find_client");
        g_clientReads = 0;
        w->findChild<QLineEdit*>("query")->setText("alice");
        QTRY_COMPARE(w->findChild<QTreeWidget*>("results")->topLevelItemCount(), 2);
        QVERIFY2(g_clientReads <= 4 * 210, qPrintable(QString::number(g_clientReads)));
    }

    void copyDescriptionTimerBelongsToItsModule()
    {
        // CrashGuard stops the timers of a module it disables: the 5 s wait must be one of them
        FakeTs3 fake;
        CopyToolsModule m;
        runItem(m, "Copy Channel Description", 1, 5);
        QCOMPARE(m.findChildren<QTimer*>().size(), 1);
        QVERIFY(m.findChildren<QTimer*>().first()->isActive());
        m.setDisabledByGuard("boom");
        QVERIFY(!m.findChildren<QTimer*>().first()->isActive());
    }

    void offlineMessageToSomeoneWhoLeftSaysSo()
    {
        FakeTs3 fake;
        OfflineMessageModule m;
        runItem(m, "Send Offline Message…", 1, 99);  // left between the right click and the menu click
        QVERIFY(!topLevel("doa_offline_message"));
        QCOMPARE(g_printed.size(), 1);
        QVERIFY(g_printed.first().contains("not on the server any more"));
        runItem(m, "Send Offline Message…", 1, 20);
        QVERIFY(topLevel("doa_offline_message"));
    }

    void refusedOfflineMessageStaysInItsWindow()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "A", 10);
        s.clients[2].uid = "RE9BLVBsdWdpbi1leGFtcGxlLTE=";
        OfflineMessageModule m;
        runItem(m, "Send Offline Message…", tab, 2);
        QPointer<QWidget> w = FakeServer::window("doa_offline_message");
        QVERIFY(w);
        w->findChild<QPlainTextEdit*>("message")->setPlainText("a long story");
        auto* send = w->findChild<QPushButton*>("send");
        send->click();
        QCOMPARE(s.count("offlineMessage"), 1);
        QVERIFY(w && w->isVisible());
        w->findChild<QPlainTextEdit*>("message")->appendPlainText("more");
        QVERIFY(!send->isEnabled());  // not twice
        m.onServerError(FakeServer::answerOf(s.sent.last(), ERROR_client_is_flooding, "flooding"));
        QVERIFY(w && w->isVisible());
        QVERIFY(send->isEnabled());
        QVERIFY2(w->findChild<QLabel*>("status")->text().contains("flooding"), qPrintable(w->findChild<QLabel*>("status")->text()));
        QVERIFY(w->findChild<QPlainTextEdit*>("message")->toPlainText().startsWith("a long story"));
        // the connection is lost before the answer: it can be sent again too
        send->click();
        m.onConnectStatusChange(tab, STATUS_DISCONNECTED, 0);
        QVERIFY(send->isEnabled());
        send->click();
        m.onServerError(FakeServer::answerOf(s.sent.last()));
        QTRY_VERIFY(!w);
        QCOMPARE(s.lastLine(), QString("Offline message sent to A."));
    }

    void failedDescriptionIsNotAnEmptyOne()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        const uint64 tab = s.addTab(1, 10);
        CopyToolsModule m;
        runItem(m, "Copy Channel Description", tab, 10);
        QCOMPARE(s.count("description"), 1);
        m.onServerError(FakeServer::answerOf(s.sent.last(), ERROR_permissions_client_insufficient, "insufficient client permissions"));
        QVERIFY2(s.lastLine().contains("insufficient client permissions"), qPrintable(s.lastLine()));
        QVERIFY(m.findChildren<QTimer*>().isEmpty() || !m.findChildren<QTimer*>().first()->isActive());
        const int lines = s.printed.size();
        runItem(m, "Copy Channel Description", tab, 10);
        m.onConnectStatusChange(tab, STATUS_DISCONNECTED, 0);
        QCOMPARE(s.printed.size(), lines + 1);
        QVERIFY2(s.lastLine().contains("Lobby") && s.lastLine().contains("not connected"), qPrintable(s.lastLine()));
        QVERIFY(!s.printedContains("has no description"));
        // the server's "ok" alone says nothing: the description comes as an event of its own, or never for an empty one
        runItem(m, "Copy Channel Description", tab, 10);
        m.onServerError(FakeServer::answerOf(s.sent.last()));
        QCOMPARE(s.printed.size(), lines + 1);
        m.onChannelDescription(tab, 10, "Welcome");
        QVERIFY2(s.lastLine().contains("Copied the description of Lobby"), qPrintable(s.lastLine()));
    }

    void multiMoveAsksForTheChannelPassword()
    {
        FakeServer s;
        s.addChannel(10, "Lobby", true);
        s.addChannel(20, "Room", false, true);
        const uint64 tab = s.addTab(1, 10);
        s.addClient(2, "Alice", 10);
        QMainWindow mw;
        auto* tree = new QTreeView(&mw);
        tree->setObjectName("ServerTreeView");
        mw.setCentralWidget(tree);
        QStandardItemModel model;
        auto* row = new QStandardItem("Alice");
        row->setData(2, 256);
        row->setData(2, 257);
        row->setData("Alice", 258);
        model.appendRow(row);
        tree->setModel(&model);
        mw.show();
        MultiMoveModule m;
        runItem(m, "Move Selected Clients Here", tab, 20);  // attaches to the tree
        tree->selectionModel()->select(model.index(0, 0), QItemSelectionModel::Select);
        FakeServer::onDialog("doa_password", [](QWidget* w) { w->findChild<QPushButton*>("cancel")->click(); });
        runItem(m, "Move Selected Clients Here", tab, 20);
        QTest::qWait(50);
        QVERIFY(s.of("move").isEmpty());
        FakeServer::onDialog("doa_password", [](QWidget* w) {
            w->findChild<QLineEdit*>("password")->setText("pw");
            w->findChild<QPushButton*>("ok")->click();
        });
        runItem(m, "Move Selected Clients Here", tab, 20);
        QTRY_COMPARE(s.count("move"), 1);
        QCOMPARE(s.sent.last().text, QString("pw"));
        m.shutdown();
    }

    void multiMoveNeverMovesANewcomerWithTheSameId()
    {
        // right click with Alice selected; she leaves and Bob joins with her id before the menu item is clicked
        FakeTs3 fake;
        QMainWindow mw;
        auto* tree = new QTreeView(&mw);
        tree->setObjectName("ServerTreeView");
        mw.setCentralWidget(tree);
        QStandardItemModel model;
        auto* row = new QStandardItem("Alice");
        const auto show = [row](int id, const QString& name) {
            row->setData(2, 256);
            row->setData(id, 257);
            row->setData(name, 258);
        };
        show(20, "Alice");
        model.appendRow(row);
        tree->setModel(&model);
        mw.show();
        MultiMoveModule m;
        runItem(m, "Move Selected Clients Here", 1, 5);  // attaches to the tree (nothing is selected yet)
        QVERIFY(g_printed.last().contains("Select clients"));
        tree->selectionModel()->select(model.index(0, 0), QItemSelectionModel::Select);
        QTest::mouseClick(tree->viewport(), Qt::RightButton, Qt::NoModifier, tree->visualRect(model.index(0, 0)).center());
        g_clients[20] = {"Bob", "BOB="};
        show(20, "Bob");
        runItem(m, "Move Selected Clients Here", 1, 5);
        QVERIFY2(g_printed.last().contains("None of the selected clients can be moved"), qPrintable(g_printed.last()));
        m.shutdown();
    }
};
DOA_TEST(ToolModuleTests)
#include "test_tool_modules.moc"
