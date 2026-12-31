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
// A faked TeamSpeak client for module tests: my tabs on one server with its channels and clients, the requests DOA
// sends (recorded with their return codes) and its chat lines. DOA's settings live in a folder of the test.
// Create one FakeServer at a time; its destructor disconnects the tabs and takes everything away again.
#pragma once

#include "core/action_queue.h"
#include "core/module.h"
#include "core/plugin.h"
#include "core/server_state.h"

#include <QApplication>
#include <QCoreApplication>
#include <QHash>
#include <QMap>
#include <QSet>
#include <QTemporaryDir>
#include <QTimer>
#include <QWidget>
#include <cstdlib>
#include <cstring>
#include <functional>

class FakeServer {
  public:
    struct Channel {
        QString name;
        uint64 parent = 0, order = 0;
        bool isDefault = false, password = false, permanent = true;
    };
    struct Client {
        QString nick;
        uint64 channel = 0;
        bool query = false;
        QString uid;
        uint64 db = 0;
        QHash<size_t, QString> texts;  // other text variables
    };
    struct Tab {
        anyID me = 0;
        QSet<uint64> subscribed;
        bool connected = true;
        int status = STATUS_CONNECTION_ESTABLISHED;  // while connected
        QString serverUid = QStringLiteral("S1");
    };
    struct Sent {
        QString what;
        uint64 tab = 0;
        uint64 target = 0;  // client, channel or ban id
        QString text;
        QByteArray rc;
        bool answered = false;
        QString more;  // a ban's seconds, a server group, "channel group@channel", an offline message's subject, "force"
    };

    QMap<uint64, Tab> tabs;
    QMap<uint64, Channel> channels;
    QMap<anyID, Client> clients;
    QList<Sent> sent;
    QStringList printed;  // DOA's chat lines, without the "[DOA Plugin]" prefix
    QList<uint64> printedTabs;
    uint64 current = 0;  // the shown tab
    QHash<size_t, qint64> serverInts, serverU64s;  // by variable and the type the SDK header gives it
    QHash<size_t, QString> serverStrings;
    QString host = QStringLiteral("127.0.0.1");
    unsigned short port = 9987;
    QSet<anyID> muted;  // locally, by me
    std::function<void(anyID client, uint64 channel)> onMove;  // somebody else is to be moved there
    std::function<void()> onChannelRead;  // runs when a channel's default flag is read
    QString newChannelName;               // the channel being created
    int clientReads = 0;                  // requests for a client's variables

    FakeServer()
    {
        self() = this;
        doa::Plugin::instance().openData(dir_.path());
        install();
    }
    ~FakeServer()
    {
        forgetDialogs();
        doa::closeDoaWindows();
        for (auto it = tabs.begin(); it != tabs.end(); ++it)
            disconnectTab(it.key());
        QCoreApplication::processEvents();
        doa::Plugin::instance().queue().abort();
        doa::Plugin::instance().closeData();
        doa::Plugin::instance().setFunctions(TS3Functions{});
        self() = nullptr;
    }

    // Tab ids are never used twice in one test run: rate limits and recent moves of earlier tests do not matter.
    uint64 addTab(anyID me, uint64 channel, const QString& nick = QStringLiteral("Me"))
    {
        static uint64 last = 1000;
        const uint64 sch = ++last;
        Tab t;
        t.me = me;
        tabs.insert(sch, t);
        addClient(me, nick, channel);
        if (!current)
            current = sch;
        return sch;
    }
    void addClient(anyID id, const QString& nick, uint64 channel, bool query = false)
    {
        Client c;
        c.nick = nick;
        c.channel = channel;
        c.query = query;
        c.uid = QStringLiteral("uid-%1").arg(id);
        c.db = 1000 + id;
        clients.insert(id, c);
    }
    void addChannel(uint64 id, const QString& name, bool isDefault = false, bool password = false, uint64 parent = 0)
    {
        Channel c;
        c.name = name;
        c.parent = parent;
        c.isDefault = isDefault;
        c.password = password;
        for (auto it = channels.cbegin(); it != channels.cend(); ++it)
            if (it->parent == parent)
                c.order = it.key();  // below the last sibling
        channels.insert(id, c);
    }
    void disconnectTab(uint64 sch)
    {
        if (!tabs[sch].connected)
            return;
        tabs[sch].connected = false;
        doa::Plugin::instance().onConnectStatus(sch, STATUS_DISCONNECTED, 0);
    }

    QString dataDir() const { return dir_.path(); }
    uint64 myDb(uint64 sch) const { return clients.value(tabs.value(sch).me).db; }

    QList<Sent> of(const QString& what) const
    {
        QList<Sent> out;
        for (const Sent& s : sent)
            if (s.what == what)
                out << s;
        return out;
    }
    int count(const QString& what) const { return static_cast<int>(of(what).size()); }
    QList<uint64> targets(const QString& what) const
    {
        QList<uint64> out;
        for (const Sent& s : of(what))
            out << s.target;
        return out;
    }
    QString lastLine() const { return printed.isEmpty() ? QString() : printed.last(); }
    bool printedContains(const QString& text) const { return !printed.filter(text).isEmpty(); }

    static doa::ServerErrorEvent answerOf(const Sent& s, unsigned error = ERROR_ok, const QString& message = QStringLiteral("ok"))
    {
        return doa::ServerErrorEvent{s.tab, error, message, QString::fromUtf8(s.rc), {}, 0};
    }
    int unanswered(const QString& what) const
    {
        int n = 0;
        for (const Sent& s : of(what))
            n += !s.answered && !s.rc.isEmpty();
        return n;
    }
    // The server's answer to every request of that kind that has none yet; returns how many there were.
    int answer(const QString& what, unsigned error = ERROR_ok, const QString& message = QStringLiteral("ok"))
    {
        int n = 0;
        for (int i = 0; i < sent.size(); ++i) {  // an answer may send more
            if (sent.at(i).what != what || sent.at(i).answered || sent.at(i).rc.isEmpty())
                continue;
            sent[i].answered = true;
            ++n;
            doa::Plugin::instance().onServerError(answerOf(sent.at(i), error, message));
        }
        return n;
    }

    // A client's own join as the tab sees it.
    doa::ClientMoveEvent enter(uint64 sch, anyID client, uint64 from, uint64 to)
    {
        clients[client].channel = to;
        doa::ClientMoveEvent ev;
        ev.kind = doa::ClientMoveEvent::Move;
        ev.sch = sch;
        ev.clientId = client;
        ev.oldChannel = from;
        ev.newChannel = to;
        return ev;
    }

    // ---- windows
    static QWidget* window(const QString& name)
    {
        for (QWidget* w : QApplication::topLevelWidgets())
            if (w->objectName() == name && w->isVisible())
                return w;
        return nullptr;
    }
    // Runs fn once the window `name` is open: for modal dialogs opened (and waited for) by the code under test.
    static void onDialog(const QString& name, std::function<void(QWidget*)> fn)
    {
        auto* t = new QTimer(qApp);
        t->setObjectName(QStringLiteral("fakeServerDialog"));
        t->setInterval(5);
        QObject::connect(t, &QTimer::timeout, t, [t, name, fn = std::move(fn), tries = 0]() mutable {
            QWidget* w = window(name);
            if (!w && ++tries < 400)
                return;
            t->stop();
            t->deleteLater();
            if (w)
                fn(w);
        });
        t->start();
    }

    static void forgetDialogs()  // the ones that did not open
    {
        qDeleteAll(qApp->findChildren<QTimer*>(QStringLiteral("fakeServerDialog")));
    }

  private:
    static FakeServer*& self()
    {
        static FakeServer* s = nullptr;
        return s;
    }
    static char* heap(const QString& text)
    {
        const QByteArray b = text.toUtf8();
        char* p = static_cast<char*>(std::malloc(static_cast<size_t>(b.size()) + 1));
        std::memcpy(p, b.constData(), static_cast<size_t>(b.size()) + 1);
        return p;
    }
    template <class T> static T* idList(const QList<T>& ids)
    {
        T* p = static_cast<T*>(std::malloc(sizeof(T) * (static_cast<size_t>(ids.size()) + 1)));
        for (int i = 0; i < ids.size(); ++i)
            p[i] = ids.at(i);
        p[ids.size()] = 0;
        return p;
    }
    static unsigned note(const char* what, uint64 tab, uint64 target, const QString& text, const char* rc, const QString& more = {})
    {
        self()->sent.append({QString::fromLatin1(what), tab, target, text, QByteArray(rc ? rc : ""), false, more});
        return ERROR_ok;
    }
    static void print(uint64 tab, const char* message)
    {
        QString line = QString::fromUtf8(message);
        line.remove(QStringLiteral("[b][DOA Plugin][/b] "));
        self()->printed << line;
        self()->printedTabs << tab;
    }
    template <class T> static unsigned found(const QHash<size_t, T>& table, size_t flag, T& out)
    {
        const auto it = table.constFind(flag);
        if (it == table.cend())
            return ERROR_parameter_invalid;
        out = it.value();
        return ERROR_ok;
    }

    void install()
    {
        TS3Functions f{};
        f.freeMemory = [](void* p) -> unsigned {
            std::free(p);
            return ERROR_ok;
        };
        f.createReturnCode = [](const char*, char* out, size_t max) {
            static int n = 0;
            strncpy_s(out, max, ("fake" + QByteArray::number(++n)).constData(), _TRUNCATE);
        };
        f.printMessage = [](uint64 tab, const char* m, PluginMessageTarget) { print(tab, m); };
        f.printMessageToCurrentTab = [](const char* m) { print(0, m); };
        f.getCurrentServerConnectionHandlerID = []() -> uint64 { return self()->current; };
        f.getServerConnectionHandlerList = [](uint64** out) -> unsigned {
            *out = idList<uint64>(self()->tabs.keys());
            return ERROR_ok;
        };
        f.getConnectionStatus = [](uint64 tab, int* status) -> unsigned {
            *status = self()->tabs.value(tab).connected && self()->tabs.contains(tab) ? self()->tabs.value(tab).status : static_cast<int>(STATUS_DISCONNECTED);
            return ERROR_ok;
        };
        f.getClientID = [](uint64 tab, anyID* id) -> unsigned {
            *id = self()->tabs.value(tab).me;
            return ERROR_ok;
        };
        f.getClientList = [](uint64, anyID** out) -> unsigned {
            *out = idList<anyID>(self()->clients.keys());
            return ERROR_ok;
        };
        f.getChannelOfClient = [](uint64, anyID id, uint64* channel) -> unsigned {
            if (!self()->clients.contains(id))
                return ERROR_client_invalid_id;
            *channel = self()->clients.value(id).channel;
            return ERROR_ok;
        };
        f.getClientVariableAsString = [](uint64, anyID id, size_t flag, char** out) -> unsigned {
            if (!self()->clients.contains(id))
                return ERROR_client_invalid_id;
            const Client c = self()->clients.value(id);
            ++self()->clientReads;
            *out = heap(flag == CLIENT_NICKNAME ? c.nick : flag == CLIENT_UNIQUE_IDENTIFIER ? c.uid : c.texts.value(flag));
            return ERROR_ok;
        };
        f.getClientVariableAsInt = [](uint64, anyID id, size_t flag, int* out) -> unsigned {
            ++self()->clientReads;
            *out = (flag == CLIENT_TYPE && self()->clients.value(id).query) || (flag == CLIENT_IS_MUTED && self()->muted.contains(id)) ? 1 : 0;
            return self()->clients.contains(id) ? ERROR_ok : ERROR_client_invalid_id;
        };
        f.getClientVariableAsUInt64 = [](uint64, anyID id, size_t flag, uint64* out) -> unsigned {
            ++self()->clientReads;
            *out = flag == CLIENT_DATABASE_ID ? self()->clients.value(id).db : 0;
            return self()->clients.contains(id) ? ERROR_ok : ERROR_client_invalid_id;
        };
        f.getChannelList = [](uint64, uint64** out) -> unsigned {
            *out = idList<uint64>(self()->channels.keys());
            return ERROR_ok;
        };
        f.getParentChannelOfChannel = [](uint64, uint64 id, uint64* parent) -> unsigned {
            *parent = self()->channels.value(id).parent;
            return ERROR_ok;
        };
        f.getChannelVariableAsString = [](uint64, uint64 id, size_t flag, char** out) -> unsigned {
            if (!self()->channels.contains(id))
                return ERROR_channel_invalid_id;
            *out = heap(flag == CHANNEL_NAME ? self()->channels.value(id).name : QString());
            return ERROR_ok;
        };
        // strict about types, like the SDK header: a UInt64 variable has no Int value
        f.getChannelVariableAsInt = [](uint64 tab, uint64 id, size_t flag, int* out) -> unsigned {
            if (flag == CHANNEL_FLAG_DEFAULT && self()->onChannelRead)
                self()->onChannelRead();
            if (!self()->channels.contains(id))
                return ERROR_channel_invalid_id;
            if (flag == CHANNEL_ORDER || flag == CHANNEL_DELETE_DELAY)
                return ERROR_parameter_invalid;
            const Channel c = self()->channels.value(id);
            *out = flag == CHANNEL_FLAG_DEFAULT          ? c.isDefault
                   : flag == CHANNEL_FLAG_PASSWORD       ? c.password
                   : flag == CHANNEL_FLAG_PERMANENT      ? c.permanent
                   : flag == CHANNEL_FLAG_ARE_SUBSCRIBED ? self()->tabs.value(tab).subscribed.contains(id)
                                                         : 0;
            return ERROR_ok;
        };
        f.getChannelVariableAsUInt64 = [](uint64, uint64 id, size_t flag, uint64* out) -> unsigned {
            if (!self()->channels.contains(id))
                return ERROR_channel_invalid_id;
            *out = flag == CHANNEL_ORDER ? self()->channels.value(id).order : 0;
            return ERROR_ok;
        };
        f.getServerVariableAsString = [](uint64 tab, size_t flag, char** out) -> unsigned {
            if (!self()->tabs.value(tab).connected)
                return ERROR_not_connected;
            if (flag == VIRTUALSERVER_UNIQUE_IDENTIFIER)
                *out = heap(self()->tabs.value(tab).serverUid);
            else if (flag == VIRTUALSERVER_NAME)
                *out = heap(QStringLiteral("Server"));
            else
                *out = heap(self()->serverStrings.value(flag));
            return ERROR_ok;
        };
        f.getServerVariableAsInt = [](uint64, size_t flag, int* out) -> unsigned {
            qint64 v = 0;
            const unsigned e = found(self()->serverInts, flag, v);
            *out = static_cast<int>(v);
            return e;
        };
        f.getServerVariableAsUInt64 = [](uint64, size_t flag, uint64* out) -> unsigned {
            qint64 v = 0;
            const unsigned e = found(self()->serverU64s, flag, v);
            *out = static_cast<uint64>(v);
            return e;
        };
        f.getServerConnectInfo = [](uint64, char* host, unsigned short* port, char* password, size_t max) -> unsigned {
            strncpy_s(host, max, self()->host.toUtf8().constData(), _TRUNCATE);
            *port = self()->port;
            *password = '\0';
            return ERROR_ok;
        };
        f.getConnectionVariableAsString = [](uint64, anyID, size_t, char**) -> unsigned { return ERROR_parameter_invalid; };
        f.getConnectionVariableAsUInt64 = [](uint64, anyID, size_t, uint64*) -> unsigned { return ERROR_parameter_invalid; };
        f.getConnectionVariableAsDouble = [](uint64, anyID, size_t, double*) -> unsigned { return ERROR_parameter_invalid; };

        f.requestClientMove = [](uint64 tab, anyID id, uint64 channel, const char* password, const char* rc) -> unsigned {
            if (self()->onMove && id != self()->tabs.value(tab).me)
                self()->onMove(id, channel);
            return note(id == self()->tabs.value(tab).me ? "moveMe" : "move", tab, id == self()->tabs.value(tab).me ? channel : id, QString::fromUtf8(password), rc);
        };
        f.requestClientPoke = [](uint64 tab, anyID id, const char* text, const char* rc) -> unsigned { return note("poke", tab, id, QString::fromUtf8(text), rc); };
        f.requestSendPrivateTextMsg = [](uint64 tab, const char* text, anyID id, const char* rc) -> unsigned { return note("message", tab, id, QString::fromUtf8(text), rc); };
        f.requestSendChannelTextMsg = [](uint64 tab, const char* text, uint64 id, const char* rc) -> unsigned {
            return note("channelMessage", tab, id, QString::fromUtf8(text), rc);
        };
        f.requestClientKickFromChannel = [](uint64 tab, anyID id, const char* text, const char* rc) -> unsigned { return note("kickChannel", tab, id, QString::fromUtf8(text), rc); };
        f.requestClientKickFromServer = [](uint64 tab, anyID id, const char* text, const char* rc) -> unsigned { return note("kickServer", tab, id, QString::fromUtf8(text), rc); };
        f.requestMessageAdd = [](uint64 tab, const char* uid, const char* subject, const char* text, const char* rc) -> unsigned {
            return note("offlineMessage", tab, 0, QString::fromUtf8(uid) + QStringLiteral(": ") + QString::fromUtf8(text), rc, QString::fromUtf8(subject));
        };
        f.banclient = [](uint64 tab, anyID id, uint64 seconds, const char* text, const char* rc) -> unsigned {
            return note("ban", tab, id, QString::fromUtf8(text), rc, QString::number(seconds));
        };
        f.bandel = [](uint64 tab, uint64 id, const char* rc) -> unsigned { return note("banDelete", tab, id, QString(), rc); };
        f.banadd = [](uint64 tab, const char* ip, const char* name, const char* uid, const char* mytsid, uint64 seconds, const char* reason, const char* rc) -> unsigned {
            const QString who = QStringList{QString::fromUtf8(ip), QString::fromUtf8(name), QString::fromUtf8(uid), QString::fromUtf8(mytsid)}.join(QLatin1Char('|'));
            return note("banAdd", tab, 0, who + QStringLiteral(": ") + QString::fromUtf8(reason), rc, QString::number(seconds));
        };
        f.requestBanList = [](uint64 tab, uint64, unsigned, const char* rc) -> unsigned { return note("banList", tab, 0, QString(), rc); };
        f.requestChannelDelete = [](uint64 tab, uint64 id, int force, const char* rc) -> unsigned {
            return note("deleteChannel", tab, id, QString(), rc, force ? QStringLiteral("force") : QString());
        };
        f.requestSetClientChannelGroup = [](uint64 tab, const uint64* group, const uint64* channel, const uint64* db, int, const char* rc) -> unsigned {
            return note("channelGroup", tab, *db, QString(), rc, QStringLiteral("%1@%2").arg(*group).arg(*channel));
        };
        f.requestServerGroupAddClient = [](uint64 tab, uint64 group, uint64 db, const char* rc) -> unsigned {
            return note("groupAdd", tab, db, QString(), rc, QString::number(group));
        };
        f.requestServerGroupDelClient = [](uint64 tab, uint64 group, uint64 db, const char* rc) -> unsigned {
            return note("groupDel", tab, db, QString(), rc, QString::number(group));
        };
        // (the lasting pair, requestMuteClients, is missing: TeamSpeak keeps such a mute in its contacts)
        f.requestMuteClientsTemporary = [](uint64 tab, const anyID* ids, const char* rc) -> unsigned {
            self()->muted.insert(*ids);
            return note("mute", tab, *ids, QString(), rc);
        };
        f.requestUnmuteClientsTemporary = [](uint64 tab, const anyID* ids, const char* rc) -> unsigned {
            self()->muted.remove(*ids);
            return note("unmute", tab, *ids, QString(), rc);
        };
        f.requestChannelDescription = [](uint64 tab, uint64 id, const char* rc) -> unsigned { return note("description", tab, id, QString(), rc); };
        f.requestChannelPermList = [](uint64 tab, uint64 id, const char* rc) -> unsigned { return note("permList", tab, id, QString(), rc); };
        f.requestConnectionInfo = [](uint64 tab, anyID id, const char* rc) -> unsigned { return note("connectionInfo", tab, id, QString(), rc); };
        f.requestClientVariables = [](uint64 tab, anyID id, const char* rc) -> unsigned { return note("clientVariables", tab, id, QString(), rc); };
        f.requestServerVariables = [](uint64 tab) -> unsigned { return note("serverVariables", tab, 0, QString(), nullptr); };
        f.requestServerGroupList = [](uint64, const char*) -> unsigned { return ERROR_ok; };
        f.requestChannelGroupList = [](uint64, const char*) -> unsigned { return ERROR_ok; };
        f.requestInfoUpdate = [](uint64 tab, PluginItemType, uint64 id) -> unsigned { return note("infoUpdate", tab, id, QString(), nullptr); };
        f.setChannelVariableAsString = [](uint64, uint64, size_t flag, const char* v) -> unsigned {
            if (flag == CHANNEL_NAME)
                self()->newChannelName = QString::fromUtf8(v);
            return ERROR_ok;
        };
        f.setChannelVariableAsInt = [](uint64, uint64, size_t, int) -> unsigned { return ERROR_ok; };
        f.setChannelVariableAsUInt64 = [](uint64, uint64, size_t, uint64) -> unsigned { return ERROR_ok; };
        f.flushChannelCreation = [](uint64 tab, uint64 parent, const char* rc) -> unsigned { return note("createChannel", tab, parent, self()->newChannelName, rc); };
        doa::Plugin::instance().setFunctions(f);
    }

    QTemporaryDir dir_;
};
