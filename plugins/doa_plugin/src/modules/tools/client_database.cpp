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
#include "modules/tools/client_database.h"

#include "core/logger.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/friends/friend_list.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/client_notes_window.h"
#include "ui/find_client_window.h"
#include "ui/nickname_history_window.h"

#include <QDir>

namespace doa {

namespace {
ClientDb* g_db = nullptr;
ClientDatabaseModule* g_module = nullptr;
}  // namespace

ClientDb* ClientDatabaseModule::db() { return g_db; }

void ClientDatabaseModule::recordEveryoneHere()
{
    if (g_module && g_module->enabled()) {
        g_module->noteTime();
        g_module->writeAll();
    }
}

void ClientDatabaseModule::init()
{
    if (!Plugin::instance().ready())
        return;  // unit tests construct and init modules without a data folder
    static ClientDb database;  // closed in shutdown(); the object itself holds no Qt SQL state afterwards
    if (database.open(QDir(Plugin::instance().settings().dir()).filePath(QStringLiteral("clients.db"))))
        g_db = &database;
    g_module = this;
    flush_.setInterval(5000);
    onTimeout(flush_, this, [this] {
        noteTime();
        if (g_db)
            g_db->flushIfDue();
    });
    flush_.start();
    // Retention (ClientDb::kRetentionDays): checked a minute after start and then daily, a few hundred clients per
    // step so a big database never holds TeamSpeak up.
    pruneStep_.setInterval(50);
    onTimeout(pruneStep_, this, [this] {
        if (!g_db || !g_db->pruneStep(pruneCutoff_, &pruneCursor_, 500, &pruned_)) {
            pruneStep_.stop();
            if (pruned_ > 0)
                logInfo(id(), QStringLiteral("Removed %1 nickname(s) of clients not seen for %2 days").arg(pruned_).arg(ClientDb::kRetentionDays));
        }
    });
    pruneDaily_.setInterval(24 * 60 * 60 * 1000);
    onTimeout(pruneDaily_, this, [this] { startPrune(); });
    pruneDaily_.start();
    after(60 * 1000, [this] { startPrune(); }, this);
    // Plugin enabled while connected: the clients already there.
    after(3000, [this] { seeEveryTab(); }, this);
}

void ClientDatabaseModule::seeEveryTab()
{
    uint64* handlers = nullptr;
    if (!ts3().getServerConnectionHandlerList || ts3().getServerConnectionHandlerList(&handlers) != ERROR_ok)
        return;
    for (uint64* p = handlers; *p; ++p)
        if (Plugin::instance().state().connected(*p) && !prot::isForeignTab(*p))
            seeAll(*p);
    ts3().freeMemory(handlers);
}

void ClientDatabaseModule::noteTime(const QDateTime& now)
{
    if (lastTime_.secsTo(now) > 60) {
        writeAll(lastTime_);
        known_.clear();
        after(60 * 1000, [this] { seeEveryTab(); }, this);  // (a connection that was lost is noticed by then)
    }
    lastTime_ = now;
}

void ClientDatabaseModule::startPrune()
{
    if (!g_db || pruneStep_.isActive())
        return;
    pruneCutoff_ = QDateTime::currentDateTime().addDays(-ClientDb::kRetentionDays);
    pruneCursor_.clear();
    pruned_ = 0;
    pruneStep_.start();
}

void ClientDatabaseModule::shutdown()
{
    flush_.stop();
    pruneStep_.stop();
    pruneDaily_.stop();
    if (enabled())  // a module CrashGuard disabled did not notice who left since then
        recordEveryoneHere();  // seen until now
    g_module = nullptr;
    known_.clear();
    servers_.clear();
    if (g_db) {
        g_db->close();  // flushes, closes and removes the Qt SQL connection while the DLL is still loaded
        g_db = nullptr;
    }
}

QList<MenuItemSpec> ClientDatabaseModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Find Client…"), I18N_NOOP("Tools"), false, [](uint64, uint64) { FindClientWindow::open(); }},
            {PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Nickname History…"), QString(), true,
             [](uint64 sch, uint64 client) { NicknameHistoryWindow::open(sch, static_cast<anyID>(client)); }},
            {PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Client Notes…"), QString(), false,
             [](uint64 sch, uint64 client) { ClientNotesWindow::open(sch, static_cast<anyID>(client)); }}};
}

void ClientDatabaseModule::recordClient(uint64 sch, anyID client)
{
    if (!g_db)
        return;
    // the client as they are now (Nickname History shows the current name): three variables, not the whole client
    ServerState& st = Plugin::instance().state();
    const QString uid = st.uid(sch, client);
    if (uid.isEmpty() || st.isQuery(sch, client))
        return;
    const QString nickname = st.nickname(sch, client);
    if (nickname.isEmpty())
        return;
    g_db->record({uid, nickname, st.serverUid(sch), st.serverName(sch), QDateTime::currentDateTime()});
}

QPair<QString, QString> ClientDatabaseModule::server(uint64 sch)
{
    auto it = servers_.find(sch);
    if (it == servers_.end() || it->first.isEmpty()) {
        ServerState& st = Plugin::instance().state();
        it = servers_.insert(sch, {st.serverUid(sch), st.serverName(sch)});
    }
    return it.value();
}

void ClientDatabaseModule::writeAll(const QDateTime& at)
{
    for (auto it = known_.cbegin(); it != known_.cend(); ++it)
        write(it.key().first, it.value(), at);
}

void ClientDatabaseModule::write(uint64 sch, const Known& k, const QDateTime& at)
{
    if (!g_db || k.uid.isEmpty() || k.nickname.isEmpty())
        return;
    const auto [uid, name] = server(sch);
    g_db->record({k.uid, k.nickname, uid, name, at});
}

void ClientDatabaseModule::see(uint64 sch, anyID client)
{
    ServerState& st = Plugin::instance().state();
    const Known k{st.uid(sch, client), st.nickname(sch, client)};
    if (k.uid.isEmpty() || st.isQuery(sch, client))
        return;  // query clients are not recorded
    known_.insert({sch, client}, k);
    write(sch, k);
}

void ClientDatabaseModule::seeAll(uint64 sch)
{
    anyID* ids = nullptr;
    if (ts3().getClientList(sch, &ids) != ERROR_ok || !ids)
        return;
    for (anyID* p = ids; *p; ++p)
        see(sch, *p);
    ts3().freeMemory(ids);
}

void ClientDatabaseModule::forgetTab(uint64 sch)
{
    for (auto it = known_.begin(); it != known_.end();) {
        if (it.key().first != sch) {
            ++it;
            continue;
        }
        write(sch, it.value());
        it = known_.erase(it);
    }
    servers_.remove(sch);
}

void ClientDatabaseModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    noteTime();
    if (status == STATUS_DISCONNECTED) {
        forgetTab(sch);  // the server name is still known from the cache
        return;
    }
    if (status != STATUS_CONNECTION_ESTABLISHED || prot::isForeignTab(sch))
        return;
    servers_.remove(sch);  // the tab may be on another server now
    after(3000, [this, sch] {
        if (Plugin::instance().state().connected(sch))
            seeAll(sch);
    }, this);
}

void ClientDatabaseModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    noteTime();
    const QPair<uint64, anyID> key{ev.sch, ev.clientId};
    const Sighting sighting = sightingOf(ev.oldChannel, ev.newChannel, ev.visibility, ev.kind == ClientMoveEvent::Subscription);
    if (sighting == Sighting::Left || sighting == Sighting::OutOfView) {  // seen until now
        if (const auto it = known_.find(key); it != known_.end()) {
            write(ev.sch, it.value());
            known_.erase(it);
        }
        return;
    }
    // joined the server (maybe with a reused client ID), became visible, or not known yet
    if (sighting != Sighting::None || !known_.contains(key))
        see(ev.sch, ev.clientId);
}

void ClientDatabaseModule::onClientUpdated(uint64 sch, anyID client)
{
    if (prot::isForeignTab(sch))
        return;
    noteTime();
    const auto it = known_.find({sch, client});
    if (it == known_.end()) {
        see(sch, client);
        return;
    }
    // most updates are mute/away/talk power: only a new nickname is a new row
    const QString nick = Plugin::instance().state().nickname(sch, client);
    if (nick.isEmpty() || nick == it->nickname)
        return;
    write(sch, it.value());  // the old name was seen until now
    it->nickname = nick;
    write(sch, it.value());
}

QString ClientDatabaseModule::infoText(uint64 sch, uint64 id, PluginItemType type)
{
    if (type != PLUGIN_CLIENT || !g_db)
        return QString();
    const QString uid = Plugin::instance().state().uid(sch, static_cast<anyID>(id));
    if (uid.isEmpty())
        return QString();
    const ClientNote n = g_db->noteAndTags(uid);
    const QString& note = n.note;
    const QStringList& tags = n.tags;
    QStringList lines;
    if (!note.trimmed().isEmpty())
        lines << i18n("Note: %1").arg(note.trimmed().section(QLatin1Char('\n'), 0, 0));
    if (!tags.isEmpty())
        lines << i18n("Tags: %1").arg(tags.join(QStringLiteral(", ")));
    return lines.join(QLatin1Char('\n'));
}

}  // namespace doa
