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
#include "modules/protection/spam_blocker.h"

#include "core/crash_guard.h"
#include "core/hub.h"
#include "core/logger.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/text_cut.h"
#include "modules/protection/context.h"
#include "ui/settings_window.h"
#include "ui/spam_blocker_page.h"

#include <QPointer>

namespace doa {

namespace {
QList<SpamBlockerModule::Blocked> g_recent;
constexpr int kRecentMax = 50;

QString typeName(MsgType t)
{
    switch (t) {
    case MsgType::Poke: return I18N_NOOP("poke");
    case MsgType::Private: return I18N_NOOP("private message");
    case MsgType::Channel: return I18N_NOOP("channel message");
    case MsgType::Server: return I18N_NOOP("server message");
    }
    return QString();
}
}  // namespace

SpamConfig SpamBlockerModule::config() { return SpamConfig::fromJson(prot::globalSection(QStringLiteral("spamBlocker"))); }

void SpamBlockerModule::saveConfig(const SpamConfig& c) { prot::saveGlobalSection(QStringLiteral("spamBlocker"), c.toJson()); }

QList<SpamBlockerModule::Blocked> SpamBlockerModule::recentlyBlocked() { return g_recent; }

void SpamBlockerModule::clearRecentlyBlocked()
{
    g_recent.clear();
    emit Hub::instance().spamBlocked();
}

void SpamBlockerModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("spamblocker"), I18N_NOOP("Spam Blocker"), [] { return new SpamBlockerPage; }});
}

QList<MenuItemSpec> SpamBlockerModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Spam Blocker…"), I18N_NOOP("Protection"), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("spamblocker")); }},
            {PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Show Blocked Messages…"), I18N_NOOP("Protection"), false,
             [](uint64, uint64) { SpamBlockerPage::showRecentlyBlocked(); }}};
}

bool SpamBlockerModule::filterPoke(uint64 sch, anyID from, const QString& fromName, const QString& fromUid, const QString& msg)
{
    return check(sch, MsgType::Poke, from, fromName, fromUid, msg);
}

bool SpamBlockerModule::filterText(uint64 sch, anyID targetMode, anyID from, const QString& fromName, const QString& fromUid, const QString& msg)
{
    const MsgType type = targetMode == TextMessageTarget_CLIENT    ? MsgType::Private
                         : targetMode == TextMessageTarget_CHANNEL ? MsgType::Channel
                                                                   : MsgType::Server;
    return check(sch, type, from, fromName, fromUid, msg);
}

bool SpamBlockerModule::check(uint64 sch, MsgType type, anyID from, const QString& fromName, const QString& fromUid, const QString& msg)
{
    if (from == 0 || prot::isForeignTab(sch))
        return false;
    // Reading the settings and folding every blocked word is not repeated for each message. Comparing costs nothing
    // while nothing was saved: both refer to the same JSON data then.
    if (const QJsonObject section = prot::globalSection(QStringLiteral("spamBlocker")); section != section_) {
        section_ = section;
        filter_.setRules(SpamConfig::fromJson(section));
    }
    const SpamConfig cfg = filter_.rules();
    ServerState& st = Plugin::instance().state();
    const QString serverUid = st.serverUid(sch);
    if (!cfg.enabled || !cfg.scope.appliesTo(serverUid))
        return false;
    if (prot::myConnections().isMyClient(sch, from))
        return false;  // my other tabs
    if (cfg.exemptTrusted && prot::isTrusted(sch, from, fromUid))
        return false;

    const QString key = fromUid.isEmpty() ? QString::number(from) : fromUid;
    const auto reason = filter_.check(sch, type, key, msg, prot::nowMs());
    if (!reason)
        return false;

    const QString what = typeName(type);
    logInfo(id(), QStringLiteral("Blocked %1 from %2: %3").arg(what, fromName, *reason));
    static quint64 serial = 0;
    g_recent.prepend({QDateTime::currentDateTime(), st.serverName(sch), what, fromName, fromUid, *reason, msg, ++serial});
    while (g_recent.size() > kRecentMax)
        g_recent.removeLast();
    emit Hub::instance().spamBlocked();
    // Never reply to ServerQuery clients, nor to a sender the client cannot see (query or not is unknown then).
    const ClientInfo sender = st.client(sch, from);
    const bool reply = cfg.autoReply.enabled && !sender.nickname.isEmpty() && !sender.isQuery && replyLimit_.allow(key, prot::nowMs());
    QString note;
    switch (type) {
    case MsgType::Poke: note = i18n("Spam Blocker blocked a poke from %1 (%2)."); break;
    case MsgType::Private: note = i18n("Spam Blocker blocked a private message from %1 (%2)."); break;
    case MsgType::Channel: note = i18n("Spam Blocker blocked a channel message from %1 (%2)."); break;
    case MsgType::Server: note = i18n("Spam Blocker blocked a server message from %1 (%2)."); break;
    }
    note = note.arg(fromName, i18n(*reason));
    if (cfg.noteIncludesText && !msg.trimmed().isEmpty())
        note = i18n("%1 Text: \"%2\"").arg(note, leftWhole(msg.simplified(), 200));
    // Leave TeamSpeak's message callback before printing or sending anything.
    const QPointer<SpamBlockerModule> self(this);
    QMetaObject::invokeMethod(
        runtimeParent(),
        [self, sch, from, fromName, note, reply, noteInChat = cfg.noteInChat, action = cfg.autoReply] {
            if (!self || !self->enabled())
                return;
            CrashGuard::run(self, "spam note", [&] {
                if (noteInChat)
                    printToTab(sch, note);
                if (reply)
                    prot::sendNotify(self, I18N_NOOP("Spam Blocker"), sch, from, action, {{QStringLiteral("nickname"), fromName}});
            });
        },
        Qt::QueuedConnection);
    return true;
}

}  // namespace doa

namespace doa {

QList<HotkeySpec> SpamBlockerModule::hotkeys() const
{
    return {{QStringLiteral("doa_spam_blocker"), I18N_NOOP("DOA Plugin: Spam Blocker settings")},
            {QStringLiteral("doa_blocked_messages"), I18N_NOOP("DOA Plugin: Show Blocked Messages")}};
}

void SpamBlockerModule::onHotkey(const QString& keyword)
{
    if (keyword == QLatin1String("doa_spam_blocker"))
        SettingsWindow::showPage(QStringLiteral("spamblocker"));
    else if (keyword == QLatin1String("doa_blocked_messages"))
        SpamBlockerPage::showRecentlyBlocked();
}

}  // namespace doa
