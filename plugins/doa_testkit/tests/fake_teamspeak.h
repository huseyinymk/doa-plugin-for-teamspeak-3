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
// A TeamSpeak made of Qt widgets (server tabs, server tree, menus) and fake TeamSpeak functions, for the testkit's tests.
#pragma once

#include "driver.h"
#include "plugin.h"

#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QStandardItemModel>
#include <QTabWidget>
#include <QTimer>
#include <QTreeView>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// the testkit finds TeamSpeak's server tabs by this class name
class ServerViewManager : public QTabWidget {
    Q_OBJECT
  public:
    using QTabWidget::QTabWidget;
};

// TeamSpeak's server tree: its context menu has the plugin's submenu
class FakeTree : public QTreeView {
    Q_OBJECT
  public:
    using QTreeView::QTreeView;
    std::function<void(QMenu*)> fired;  // "Do It" was triggered (the context menu)

  protected:
    void contextMenuEvent(QContextMenuEvent* e) override
    {
        QMenu menu(this);
        QMenu* doa = menu.addMenu(QStringLiteral("DOA Plugin"));
        connect(doa->addAction(QStringLiteral("Do It")), &QAction::triggered, this, [this, &menu] {
            if (fired)
                fired(&menu);
        });
        menu.exec(e->globalPos());
    }
};

class Fake : public QObject {
    Q_OBJECT
  public:
    static inline Fake* g = nullptr;
    static inline uint64 nextSch = 1;  // never reused between tests (the driver is one object for the whole run)

    QMainWindow win;
    ServerViewManager* tabs = nullptr;
    QMenu* doaMenu = nullptr;
    QAction* options = nullptr;
    QAction* quit = nullptr;
    QHash<uint64, int> status;  // every open tab
    QHash<uint64, QString> nick, host;
    QHash<QString, QString> refuse;  // nickname -> the server's reason
    bool holdConnect = false, holdDisconnect = false, holdChannels = false;
    QHash<QPair<int, int>, int> ints;         // (client, variable)
    QHash<QPair<int, int>, QString> strings;  // (client, variable)
    QString newChannel;
    QStringList typed;  // what was sent with Enter in a chat line

    explicit Fake(const QString& config) : config_(config.toUtf8())
    {
        g = this;
        tabs = new ServerViewManager(&win);
        tabs->setTabsClosable(true);
        win.setCentralWidget(tabs);
        win.resize(800, 600);
        QMenu* conn = win.menuBar()->addMenu(QStringLiteral("&Connections"));
        quit = conn->addAction(QStringLiteral("&Quit"));
        quit->setShortcut(QKeySequence(static_cast<int>(Qt::CTRL) | static_cast<int>(Qt::Key_Q)));
        options = win.menuBar()->addMenu(QStringLiteral("&Tools"))->addAction(QStringLiteral("&Options"));
        doaMenu = win.menuBar()->addMenu(QStringLiteral("DOA Plugin"));
        connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int i) { closeTab(i); });
        openTab(QStringLiteral("real server"), QStringLiteral("ts.example.com"), STATUS_DISCONNECTED);
        win.show();
    }
    ~Fake() override { g = nullptr; }

    uint64 openTab(const QString& name, const QString& address, int st, int at = -1, uint64 handle = 0)
    {
        const uint64 sch = handle ? handle : nextSch++;
        auto* page = new QWidget;
        page->setProperty("sch", QVariant::fromValue<qulonglong>(sch));
        auto* lay = new QHBoxLayout(page);
        auto* tree = new FakeTree(page);
        tree->setObjectName(QStringLiteral("ServerTreeView"));
        auto* model = new QStandardItemModel(tree);
        auto item = [](const QString& text, int type, int id) {
            auto* it = new QStandardItem(text);
            it->setData(type, 256);
            it->setData(id, 257);
            it->setData(text, 258);
            return it;
        };
        QStandardItem* room = item(QStringLiteral("Room"), 1, 10);
        room->appendRow(item(QStringLiteral("Bot1"), 2, 5));
        model->appendRow(room);
        tree->setModel(model);
        auto* chat = new QLineEdit(page);
        chat->setObjectName(QStringLiteral("ChatLineEdit"));
        connect(chat, &QLineEdit::returnPressed, this, [this, chat] { typed << chat->text(); });
        lay->addWidget(tree);
        lay->addWidget(chat);
        status[sch] = st;
        nick[sch] = name;
        host[sch] = address;
        tabs->setCurrentIndex(at < 0 ? tabs->addTab(page, name) : tabs->insertTab(at, page, name));
        return sch;
    }
    void closeTab(int i)
    {
        QWidget* page = tabs->widget(i);
        status.remove(page->property("sch").toULongLong());
        tabs->removeTab(i);
        page->deleteLater();
    }
    int indexOf(uint64 sch) const
    {
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("sch").toULongLong() == sch)
                return i;
        return -1;
    }
    uint64 schOf(const QString& name) const  // the newest open tab of that nickname
    {
        uint64 best = 0;
        for (auto it = nick.cbegin(); it != nick.cend(); ++it)
            if (it.value() == name && status.contains(it.key()) && it.key() > best)
                best = it.key();
        return best;
    }
    FakeTree* tree(uint64 sch) const { return tabs->widget(indexOf(sch))->findChild<FakeTree*>(); }

    void setStatus(uint64 sch, int st)
    {
        status[sch] = st;
        ts3plugin_onConnectStatusChangeEvent(sch, st, 0);
    }
    void established(uint64 sch) { setStatus(sch, STATUS_CONNECTION_ESTABLISHED); }
    void lost(uint64 sch) { setStatus(sch, STATUS_DISCONNECTED); }

    static char* dup(const QString& s) { return _strdup(s.toUtf8().constData()); }

    static TS3Functions functions()
    {
        TS3Functions f{};
        f.freeMemory = [](void* p) -> unsigned int { free(p); return ERROR_ok; };
        f.getConfigPath = [](char* path, size_t n) { strncpy_s(path, n, g->config_.constData(), _TRUNCATE); };
        f.createReturnCode = [](const char* id, char* out, size_t n) {
            static int serial = 0;
            _snprintf_s(out, n, _TRUNCATE, "PR:%s:%d", id, ++serial);
        };
        f.getCurrentServerConnectionHandlerID = []() -> uint64 { return g->tabs->currentWidget() ? g->tabs->currentWidget()->property("sch").toULongLong() : 0; };
        f.getServerConnectionHandlerList = [](uint64** out) -> unsigned int {
            const QList<uint64> all = g->status.keys();
            *out = static_cast<uint64*>(calloc(static_cast<size_t>(all.size()) + 1, sizeof(uint64)));
            std::copy(all.begin(), all.end(), *out);
            return ERROR_ok;
        };
        f.getConnectionStatus = [](uint64 sch, int* st) -> unsigned int {
            *st = g->status.value(sch, STATUS_DISCONNECTED);
            return g->status.contains(sch) ? ERROR_ok : ERROR_invalid_server_connection_handler_id;
        };
        f.getServerConnectInfo = [](uint64 sch, char* host, unsigned short* port, char*, size_t n) -> unsigned int {
            strncpy_s(host, n, g->host.value(sch).toUtf8().constData(), _TRUNCATE);
            *port = 9987;
            return ERROR_ok;
        };
        f.guiConnect = [](enum PluginConnectTab, const char*, const char* address, const char*, const char* nickname, const char*, const char*, const char*, const char*,
                          const char*, const char*, const char*, const char*, const char*, uint64* out) -> unsigned int {
            const QString name = QString::fromUtf8(nickname);
            const uint64 sch = g->openTab(name, QString::fromUtf8(address).section(':', 0, 0), STATUS_CONNECTING);
            *out = sch;
            if (!g->holdConnect)
                QTimer::singleShot(20, g, [sch, name] {
                    if (!g->refuse.contains(name))
                        return g->established(sch);
                    g->lost(sch);  // the reason comes after the status: the testkit must not depend on the order
                    ts3plugin_onServerErrorEvent(sch, g->refuse.value(name).toUtf8().constData(), 0x0d01, "", "");
                });
            return ERROR_ok;
        };
        f.stopConnection = [](uint64 sch, const char*) -> unsigned int {
            if (g->status.value(sch, STATUS_DISCONNECTED) == STATUS_DISCONNECTED)
                return ERROR_not_connected;
            if (!g->holdDisconnect)
                QTimer::singleShot(20, g, [sch] { g->lost(sch); });
            return ERROR_ok;
        };
        f.getClientSelfVariableAsString = [](uint64 sch, size_t, char** out) -> unsigned int { *out = dup(g->nick.value(sch)); return ERROR_ok; };
        f.setClientSelfVariableAsInt = [](uint64, size_t, int) -> unsigned int { return ERROR_ok; };
        f.flushClientSelfUpdates = [](uint64, const char*) -> unsigned int { return ERROR_ok; };
        f.getClientID = [](uint64, anyID* out) -> unsigned int { *out = 1; return ERROR_ok; };
        f.getClientList = [](uint64, anyID** out) -> unsigned int {
            *out = static_cast<anyID*>(calloc(3, sizeof(anyID)));
            (*out)[0] = 5;
            (*out)[1] = 6;
            return ERROR_ok;
        };
        f.getClientVariableAsInt = [](uint64, anyID c, size_t v, int* out) -> unsigned int { *out = g->ints.value({c, static_cast<int>(v)}); return ERROR_ok; };
        f.getClientVariableAsUInt64 = [](uint64, anyID, size_t, uint64* out) -> unsigned int { *out = 8; return ERROR_ok; };
        f.getClientVariableAsString = [](uint64, anyID c, size_t v, char** out) -> unsigned int {
            *out = dup(g->strings.value({c, static_cast<int>(v)}));
            return ERROR_ok;
        };
        f.getChannelOfClient = [](uint64, anyID, uint64* out) -> unsigned int { *out = 10; return ERROR_ok; };
        f.getChannelList = [](uint64, uint64** out) -> unsigned int { *out = static_cast<uint64*>(calloc(1, sizeof(uint64))); return ERROR_ok; };
        f.setChannelVariableAsString = [](uint64, uint64, size_t, const char* v) -> unsigned int { g->newChannel = QString::fromUtf8(v); return ERROR_ok; };
        f.setChannelVariableAsInt = [](uint64, uint64, size_t, int) -> unsigned int { return ERROR_ok; };
        f.getChannelVariableAsString = [](uint64, uint64, size_t, char** out) -> unsigned int { *out = dup(g->newChannel); return ERROR_ok; };
        f.flushChannelCreation = [](uint64 sch, uint64, const char*) -> unsigned int {
            if (!g->holdChannels)
                QTimer::singleShot(20, g, [sch] { ts3plugin_onNewChannelCreatedEvent(sch, 77, 0, 1, "", ""); });
            return ERROR_ok;
        };
        return f;
    }

  private:
    QByteArray config_;
};
