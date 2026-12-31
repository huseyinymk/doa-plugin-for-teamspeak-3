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
#include "modules/tools/chat_logger.h"

#include "core/hub.h"
#include "core/logger.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/chatlog/chat_export.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/chat_log_window.h"
#include "ui/chat_logger_page.h"
#include "ui/settings_window.h"

#include <QDir>

namespace doa {

namespace {
ChatLogDb* g_db = nullptr;
ChatLoggerModule* g_module = nullptr;  // for the static pruneNow()
ChatLogConfig g_config;
constexpr int kBusyRetryMs = 30000;
const QString& sectionKey()
{
    static const QString k = QString::fromLatin1("chatLog");
    return k;
}
}  // namespace

ChatLogConfig ChatLogConfig::load()
{
    const QJsonObject o = prot::globalSection(sectionKey());
    ChatLogConfig c;
    c.enabled = o.value(QStringLiteral("enabled")).toBool(true);
    c.logOwn = o.value(QStringLiteral("logOwn")).toBool(true);
    c.maxRows = static_cast<qint64>(o.value(QStringLiteral("maxRows")).toDouble(1000000));
    c.maxDays = o.value(QStringLiteral("maxDays")).toInt(0);
    if (o.contains(QStringLiteral("scope")))
        c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    return c;
}

void ChatLogConfig::save() const
{
    prot::saveGlobalSection(sectionKey(), {{QStringLiteral("enabled"), enabled},
                                           {QStringLiteral("logOwn"), logOwn},
                                           {QStringLiteral("maxRows"), static_cast<double>(maxRows)},
                                           {QStringLiteral("maxDays"), maxDays},
                                           {QStringLiteral("scope"), scope.toJson()}});
}

ChatLogDb* ChatLoggerModule::db() { return g_db; }

void ChatLoggerModule::settingsChanged()
{
    const ChatLogConfig before = g_config;
    g_config = ChatLogConfig::load();
    const auto tighter = [](qint64 now, qint64 was) { return now > 0 && (was <= 0 || now < was); };
    // also while a deletion is running: a limit raised again (after a typing mistake) must end it at once
    if (tighter(g_config.maxRows, before.maxRows) || tighter(g_config.maxDays, before.maxDays) || (g_db && g_db->pruning()))
        pruneNow();
}

void ChatLoggerModule::pruneNow()
{
    // a big deletion (a much lower limit after Apply) runs in parts: TeamSpeak never waits for all of it.
    // A run already going on continues to the new limits.
    if (!g_db || !g_module || !g_module->enabled())
        return;
    if (g_db->beginPrune(g_config.maxRows, g_config.maxDays) && !g_module->pruneStep_.isActive()) {
        g_module->pruned_ = 0;
        g_module->pruneStep_.start();
    }
}

void ChatLoggerModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("chatlog"), I18N_NOOP("Chat Logger"), [] { return new ChatLoggerPage; }});
    if (!Plugin::instance().ready())
        return;  // unit tests construct and init modules without a data folder
    g_config = ChatLogConfig::load();
    if (!Plugin::instance().settings().globalRead()) {
        // The limits are the defaults: the user's own may have been higher, and what is deleted does not come back. Kept
        // in the settings, for the next start too: a damaged file was set aside, so by then nothing tells about it.
        g_config.maxRows = 0;
        g_config.maxDays = 0;
        g_config.save();
    }
    static ChatLogDb database;  // closed in shutdown()
    if (database.open(QDir(Plugin::instance().settings().dir()).filePath(QStringLiteral("chatlog.db"))))
        g_db = &database;
    g_module = this;
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, [] { settingsChanged(); });  // e.g. a backup was restored
    flush_.setInterval(2000);
    onTimeout(flush_, this, [] {
        if (g_db)
            g_db->flushIfDue();
    });
    flush_.start();
    prune_.setInterval(60 * 60 * 1000);
    onTimeout(prune_, this, [] { pruneNow(); });
    prune_.start();
    pruneStep_.setInterval(20);
    onTimeout(pruneStep_, this, [this] {
        const int n = g_db ? g_db->pruneStep(300) : 0;
        pruned_ += n;
        if (n > 0)
            return;
        pruneStep_.stop();
        if (g_db && g_db->pruning()) {  // another program is writing the database: goes on later
            after(kBusyRetryMs, [this] { pruneStep_.start(); }, this);
            return;
        }
        if (pruned_ > 0)
            logInfo(id(), QStringLiteral("Removed %1 old chat log entries").arg(pruned_));
    });
    after(10000, [] { pruneNow(); }, this);
    // rows logged before the search index existed (or by an earlier version) join it a part at a time
    indexStep_.setInterval(50);
    onTimeout(indexStep_, this, [this] {
        if (g_db && g_db->indexStep(200) > 0)
            return;
        indexStep_.stop();
        if (g_db && !g_db->indexComplete())  // another program is writing the database: goes on later
            after(kBusyRetryMs, [this] { indexStep_.start(); }, this);
    });
    if (g_db && !g_db->indexComplete())
        after(15000, [this] { indexStep_.start(); }, this);
}

void ChatLoggerModule::shutdown()
{
    flush_.stop();
    prune_.stop();
    pruneStep_.stop();
    indexStep_.stop();
    g_module = nullptr;
    if (g_db) {
        g_db->close();  // flushes, closes and removes the Qt SQL connection while the DLL is still loaded
        g_db = nullptr;
    }
}

QList<MenuItemSpec> ChatLoggerModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Chat Log…"), I18N_NOOP("Tools"), false, [](uint64, uint64) { ChatLogWindow::open(); }}};
}

void ChatLoggerModule::onChatMessage(const ChatMessage& m)
{
    if (!g_db || !g_config.enabled || prot::isForeignTab(m.sch))
        return;
    ServerState& st = Plugin::instance().state();
    const QString serverUid = st.serverUid(m.sch);
    if (!g_config.scope.appliesTo(serverUid))
        return;
    // Several of my tabs can see the same message (a message between two of my tabs, a channel two of them are in,
    // a server message): one copy is written (chatCopy).
    const MyConnections conns = prot::myConnections();
    ChatCopyFacts f;
    f.kind = int(m.kind);
    f.mine = m.mine;
    f.fromMyOtherTab = !m.mine && m.from && conns.isMyClient(m.sch, m.from);
    f.primaryTab = conns.sameServer(m.sch).isEmpty() || conns.isPrimary(m.sch);
    const uint64 myChannel = m.kind == ChatMessage::Channel ? st.myChannel(m.sch) : 0;
    if (m.kind == ChatMessage::Channel)
        for (uint64 tab : conns.sameServer(m.sch))
            if (tab < m.sch && st.myChannel(tab) == myChannel)
                f.lowerTabInChannel = true;
    const ChatCopy copy = chatCopy(f);
    const bool mine = m.mine || copy == ChatCopy::LogAsMine;
    if (copy == ChatCopy::Skip || (mine && !g_config.logOwn))
        return;
    ChatEntry e;
    e.at = QDateTime::currentDateTime();
    e.serverUid = serverUid;
    e.serverName = st.serverName(m.sch);
    static const char* kinds[] = {"poke", "private", "channel", "server"};
    e.kind = QString::fromLatin1(kinds[qBound(0, int(m.kind), 3)]);
    if (m.kind == ChatMessage::Channel)
        e.channelName = st.channel(m.sch, myChannel).name;
    e.fromNick = m.fromName;
    e.fromUid = m.fromUid;
    if (m.kind == ChatMessage::Private || m.kind == ChatMessage::Poke) {
        e.toNick = st.nickname(m.sch, m.to);
        e.toUid = st.uid(m.sch, m.to);
    }
    e.text = m.blocked ? kBlockedPrefix + m.text : m.text;
    e.mine = mine;
    g_db->add(e);  // queued: this runs inside TeamSpeak's callback
}

}  // namespace doa
