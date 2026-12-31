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
// A small simulated TeamSpeak for module tests: server tabs with channels and clients, my own (self) variables, and
// what DOA asked for. Clients in channels I am neither in nor subscribed to are invisible, as in TeamSpeak.
// Header only; every test file that includes it shares the one simulation (tests run one after another).
#pragma once

#include "core/plugin.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "core/trusted_list.h"

#include <QMap>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <cstdlib>
#include <cstring>
#include <memory>

namespace faketabs {

struct FakeClient {
    QString nick, uid;
    uint64 channel = 0;
    bool recording = false;
    bool query = false;
    QString serverGroups;  // "8,77"
};

struct FakeChannel {
    QString name;
    uint64 parent = 0;
    bool subscribed = true;
    bool password = false;
    int maxClients = -1;  // -1 = unlimited
    int maxFamily = -1;   // -1 = unlimited
};

struct FakeTab {
    int status = STATUS_CONNECTION_ESTABLISHED;
    QString server = QStringLiteral("S1");
    anyID me = 1;
    QMap<anyID, FakeClient> clients;
    QMap<uint64, FakeChannel> channels;
    QHash<size_t, int> selfInts;  // CLIENT_AWAY, CLIENT_INPUT_MUTED, CLIENT_OUTPUT_MUTED
    QString awayMessage;
};

inline QMap<uint64, FakeTab> g_tabs;
inline uint64 g_current = 0;
inline QString g_configPath;
inline int g_returnCodes = 0;
inline unsigned g_moveError = ERROR_ok;
// what DOA did
inline QStringList g_printed;                        // chat lines
inline QList<QPair<anyID, QString>> g_sent;          // private messages
inline QList<uint64> g_moves;                        // channels I was moved to
inline QString g_moveRc;                             // return code of the last one
inline QList<uint64> g_subscribed, g_unsubscribed;   // channel ids
inline int g_clientReads = 0;                        // CLIENT_DATABASE_ID reads: one per full client record

inline char* heapCopy(const QByteArray& b)
{
    char* p = static_cast<char*>(std::malloc(static_cast<size_t>(b.size()) + 1));
    std::memcpy(p, b.constData(), static_cast<size_t>(b.size()) + 1);
    return p;
}
template <class T, class L> T* heapList(const L& ids)
{
    auto* out = static_cast<T*>(std::malloc(sizeof(T) * (static_cast<size_t>(ids.size()) + 1)));
    int i = 0;
    for (const auto id : ids)
        out[i++] = static_cast<T>(id);
    out[i] = 0;
    return out;
}
inline FakeTab* tabOf(uint64 sch)
{
    const auto it = g_tabs.find(sch);
    return it == g_tabs.end() || it->status != STATUS_CONNECTION_ESTABLISHED ? nullptr : &it.value();
}
inline FakeChannel* channelOf(uint64 sch, uint64 cid)
{
    FakeTab* t = tabOf(sch);
    return t && t->channels.contains(cid) ? &t->channels[cid] : nullptr;
}
inline bool visible(const FakeTab& t, const FakeClient& c)
{
    return c.channel == t.clients.value(t.me).channel || t.channels.value(c.channel).subscribed;
}
inline FakeClient* clientOf(uint64 sch, anyID id)
{
    FakeTab* t = tabOf(sch);
    return t && t->clients.contains(id) && visible(*t, t->clients.value(id)) ? &t->clients[id] : nullptr;
}

inline TS3Functions functions()
{
    TS3Functions f{};
    f.freeMemory = [](void* p) -> unsigned { std::free(p); return ERROR_ok; };
    f.getConfigPath = [](char* out, size_t max) { strncpy_s(out, max, g_configPath.toUtf8().constData(), _TRUNCATE); };
    f.createReturnCode = [](const char*, char* out, size_t max) { strncpy_s(out, max, ("rc" + QByteArray::number(++g_returnCodes)).constData(), _TRUNCATE); };
    f.printMessage = [](uint64, const char* m, PluginMessageTarget) { g_printed << QString::fromUtf8(m); };
    f.printMessageToCurrentTab = [](const char* m) { g_printed << QString::fromUtf8(m); };
    f.getCurrentServerConnectionHandlerID = []() -> uint64 { return g_current; };
    f.getServerConnectionHandlerList = [](uint64** out) -> unsigned { *out = heapList<uint64>(g_tabs.keys()); return ERROR_ok; };
    f.getConnectionStatus = [](uint64 sch, int* s) -> unsigned {
        *s = g_tabs.contains(sch) ? g_tabs[sch].status : static_cast<int>(STATUS_DISCONNECTED);
        return ERROR_ok;
    };
    f.getServerVariableAsString = [](uint64 sch, size_t flag, char** out) -> unsigned {
        const FakeTab* t = tabOf(sch);
        if (!t)
            return ERROR_not_connected;
        *out = heapCopy((flag == VIRTUALSERVER_UNIQUE_IDENTIFIER ? t->server : QStringLiteral("Server ") + t->server).toUtf8());
        return ERROR_ok;
    };
    f.getServerVariableAsInt = [](uint64, size_t, int* v) -> unsigned { *v = 0; return ERROR_ok; };
    // clients
    f.getClientID = [](uint64 sch, anyID* id) -> unsigned {
        const FakeTab* t = tabOf(sch);
        *id = t ? t->me : anyID(0);
        return t ? ERROR_ok : ERROR_not_connected;
    };
    f.getClientList = [](uint64 sch, anyID** out) -> unsigned {
        const FakeTab* t = tabOf(sch);
        if (!t)
            return ERROR_not_connected;
        QList<anyID> ids;
        for (auto it = t->clients.cbegin(); it != t->clients.cend(); ++it)
            if (visible(*t, it.value()))
                ids << it.key();
        *out = heapList<anyID>(ids);
        return ERROR_ok;
    };
    f.getChannelOfClient = [](uint64 sch, anyID id, uint64* c) -> unsigned {
        const FakeClient* cl = clientOf(sch, id);
        *c = cl ? cl->channel : 0;
        return cl ? ERROR_ok : ERROR_client_invalid_id;
    };
    f.getClientVariableAsString = [](uint64 sch, anyID id, size_t flag, char** out) -> unsigned {
        const FakeClient* cl = clientOf(sch, id);
        if (!cl)
            return ERROR_client_invalid_id;
        *out = heapCopy((flag == CLIENT_NICKNAME ? cl->nick : flag == CLIENT_UNIQUE_IDENTIFIER ? cl->uid : flag == CLIENT_SERVERGROUPS ? cl->serverGroups : QString()).toUtf8());
        return ERROR_ok;
    };
    f.getClientVariableAsInt = [](uint64 sch, anyID id, size_t flag, int* v) -> unsigned {
        const FakeClient* cl = clientOf(sch, id);
        *v = cl && ((flag == CLIENT_IS_RECORDING && cl->recording) || (flag == CLIENT_TYPE && cl->query)) ? 1 : 0;
        return cl ? ERROR_ok : ERROR_client_invalid_id;
    };
    f.getClientVariableAsUInt64 = [](uint64 sch, anyID id, size_t flag, uint64* v) -> unsigned {
        *v = 0;
        if (flag == CLIENT_DATABASE_ID)
            ++g_clientReads;
        return clientOf(sch, id) ? ERROR_ok : ERROR_client_invalid_id;
    };
    // my own variables: unreadable while disconnected, but the tab keeps them
    f.getClientSelfVariableAsInt = [](uint64 sch, size_t flag, int* v) -> unsigned {
        const FakeTab* t = tabOf(sch);
        *v = t ? t->selfInts.value(flag) : 0;
        return t ? ERROR_ok : ERROR_not_connected;
    };
    f.getClientSelfVariableAsString = [](uint64 sch, size_t flag, char** out) -> unsigned {
        const FakeTab* t = tabOf(sch);
        if (!t)
            return ERROR_not_connected;
        *out = heapCopy((flag == CLIENT_AWAY_MESSAGE ? t->awayMessage : QString()).toUtf8());
        return ERROR_ok;
    };
    f.setClientSelfVariableAsInt = [](uint64 sch, size_t flag, int v) -> unsigned {
        FakeTab* t = tabOf(sch);
        if (t)
            t->selfInts[flag] = v;
        return t ? ERROR_ok : ERROR_not_connected;
    };
    f.setClientSelfVariableAsString = [](uint64 sch, size_t flag, const char* v) -> unsigned {
        FakeTab* t = tabOf(sch);
        if (t && flag == CLIENT_AWAY_MESSAGE)
            t->awayMessage = QString::fromUtf8(v);
        return t ? ERROR_ok : ERROR_not_connected;
    };
    f.flushClientSelfUpdates = [](uint64, const char*) -> unsigned { return ERROR_ok; };
    // channels
    f.getChannelList = [](uint64 sch, uint64** out) -> unsigned {
        const FakeTab* t = tabOf(sch);
        if (!t)
            return ERROR_not_connected;
        *out = heapList<uint64>(t->channels.keys());
        return ERROR_ok;
    };
    f.getChannelVariableAsString = [](uint64 sch, uint64 cid, size_t flag, char** out) -> unsigned {
        const FakeChannel* c = channelOf(sch, cid);
        if (!c)
            return ERROR_channel_invalid_id;
        *out = heapCopy((flag == CHANNEL_NAME ? c->name : QString()).toUtf8());
        return ERROR_ok;
    };
    f.getChannelVariableAsInt = [](uint64 sch, uint64 cid, size_t flag, int* v) -> unsigned {
        const FakeChannel* c = channelOf(sch, cid);
        *v = 0;
        if (!c)
            return ERROR_channel_invalid_id;
        switch (flag) {
        case CHANNEL_FLAG_ARE_SUBSCRIBED: *v = c->subscribed; break;
        case CHANNEL_FLAG_PASSWORD: *v = c->password; break;
        case CHANNEL_FLAG_MAXCLIENTS_UNLIMITED: *v = c->maxClients < 0; break;
        case CHANNEL_MAXCLIENTS: *v = c->maxClients; break;
        case CHANNEL_FLAG_MAXFAMILYCLIENTS_UNLIMITED: *v = c->maxFamily < 0; break;
        case CHANNEL_MAXFAMILYCLIENTS: *v = c->maxFamily; break;
        default: break;
        }
        return ERROR_ok;
    };
    f.getChannelVariableAsUInt64 = [](uint64, uint64, size_t, uint64* v) -> unsigned { *v = 0; return ERROR_ok; };
    f.getParentChannelOfChannel = [](uint64 sch, uint64 cid, uint64* parent) -> unsigned {
        const FakeChannel* c = channelOf(sch, cid);
        *parent = c ? c->parent : 0;
        return c ? ERROR_ok : ERROR_channel_invalid_id;
    };
    f.getChannelClientList = [](uint64 sch, uint64 cid, anyID** out) -> unsigned {
        const FakeTab* t = tabOf(sch);
        if (!t || !t->channels.contains(cid))
            return ERROR_channel_invalid_id;
        QList<anyID> ids;
        for (auto it = t->clients.cbegin(); it != t->clients.cend(); ++it)
            if (it->channel == cid && visible(*t, it.value()))
                ids << it.key();
        *out = heapList<anyID>(ids);
        return ERROR_ok;
    };
    f.requestChannelSubscribe = [](uint64 sch, const uint64* ids, const char*) -> unsigned {
        for (; *ids; ++ids) {
            g_subscribed << *ids;
            if (FakeChannel* c = channelOf(sch, *ids))
                c->subscribed = true;
        }
        return ERROR_ok;
    };
    f.requestChannelUnsubscribe = [](uint64 sch, const uint64* ids, const char*) -> unsigned {
        for (; *ids; ++ids) {
            g_unsubscribed << *ids;
            if (FakeChannel* c = channelOf(sch, *ids))
                c->subscribed = false;
        }
        return ERROR_ok;
    };
    // requests
    f.requestClientMove = [](uint64, anyID, uint64 channel, const char*, const char* rc) -> unsigned {
        g_moveRc = QString::fromUtf8(rc);
        if (g_moveError == ERROR_ok)
            g_moves << channel;
        return g_moveError;
    };
    f.requestSendChannelTextMsg = [](uint64, const char*, uint64, const char*) -> unsigned { return ERROR_ok; };
    f.requestSendPrivateTextMsg = [](uint64, const char* msg, anyID to, const char*) -> unsigned {
        g_sent.append({to, QString::fromUtf8(msg)});
        return ERROR_ok;
    };
    return f;
}

// Plugin::init() creates the settings services (and every module); a test of one module needs the services only.
// The standard lets an explicit instantiation name private members, so plugin.h needs no test hook.
struct SettingsTag {
    using type = std::unique_ptr<doa::SettingsStore> doa::Plugin::*;
    friend type memberOf(SettingsTag);
};
struct TrustedTag {
    using type = std::unique_ptr<doa::TrustedList> doa::Plugin::*;
    friend type memberOf(TrustedTag);
};
template <class Tag, typename Tag::type Member> struct Expose {
    friend typename Tag::type memberOf(Tag) { return Member; }
};
template struct Expose<SettingsTag, &doa::Plugin::settings_>;
template struct Expose<TrustedTag, &doa::Plugin::trusted_>;

// Sets everything up for one test function and takes it down again. Put it before the module under test.
class Scene {
  public:
    Scene()
    {
        g_tabs.clear();
        g_current = 0;
        g_moveError = ERROR_ok;
        g_printed.clear();
        g_sent.clear();
        g_moves.clear();
        g_moveRc.clear();
        g_returnCodes = 0;
        g_subscribed.clear();
        g_unsubscribed.clear();
        g_clientReads = 0;
        g_configPath = dir_.path();
        doa::Plugin& p = doa::Plugin::instance();
        p.setFunctions(functions());
        auto store = std::make_unique<doa::SettingsStore>(dir_.filePath(QStringLiteral("doa-plugin")));
        p.*memberOf(TrustedTag()) = std::make_unique<doa::TrustedList>(*store);
        p.*memberOf(SettingsTag()) = std::move(store);
    }
    ~Scene()
    {
        for (const uint64 sch : g_tabs.keys())
            doa::Plugin::instance().state().onConnectStatus(sch, STATUS_CONNECTING);  // no cached server name stays
        doa::Plugin& p = doa::Plugin::instance();
        (p.*memberOf(TrustedTag())).reset();
        (p.*memberOf(SettingsTag())).reset();
        p.setFunctions(TS3Functions{});
    }
    // A connected tab: I am client 1 ("Me") in channel 10 "Lobby"; channel 20 "Room" exists too.
    FakeTab& addTab(uint64 sch, const QString& server = QStringLiteral("S1"))
    {
        FakeTab t;
        t.server = server;
        t.clients.insert(1, {QStringLiteral("Me"), QStringLiteral("ME="), 10, false, false});
        t.channels.insert(10, {QStringLiteral("Lobby")});
        t.channels.insert(20, {QStringLiteral("Room")});
        g_tabs.insert(sch, t);
        doa::Plugin::instance().state().onConnectStatus(sch, STATUS_CONNECTING);
        if (!g_current)
            g_current = sch;
        return g_tabs[sch];
    }
    QString path() const { return dir_.path(); }

  private:
    QTemporaryDir dir_;
};

// A module's delayed calls (doa::after(…, module), e.g. seconds after connecting) run now.
inline void runDelayed(QObject& module)
{
    for (QTimer* t : module.findChildren<QTimer*>())
        if (t->isActive() && t->isSingleShot())
            t->start(0);
    QTest::qWait(20);
}

inline bool printed(const QString& part)
{
    for (const QString& l : g_printed)
        if (l.contains(part))
            return true;
    return false;
}

}  // namespace faketabs
