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
#include "modules/protection/notifier.h"

#include "core/logger.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/protection/guard_tabs.h"
#include "logic/protection/notifier_logic.h"
#include "modules/protection/context.h"
#include "ui/notifier_page.h"
#include "ui/settings_window.h"
#include "ui/tray_notify.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonObject>

#include <algorithm>

namespace doa {

namespace {
QJsonObject storedRules(const QString& serverUid)
{
    return prot::serverSection(serverUid, QStringLiteral("notifier")).value(QStringLiteral("rules")).toObject();
}
}  // namespace

QMap<uint64, NotifierRule> NotifierModule::rules(const QString& serverUid)
{
    QMap<uint64, NotifierRule> out;
    const QJsonObject o = storedRules(serverUid);
    for (auto it = o.begin(); it != o.end(); ++it)
        out.insert(it.key().toULongLong(), NotifierRule::fromJson(it.value().toObject()));
    return out;
}

NotifierRule NotifierModule::rule(const QString& serverUid, uint64 channel)
{
    NotifierRule none;
    none.enabled = false;
    if (!channel)
        return none;
    const QJsonValue v = storedRules(serverUid).value(QString::number(channel));  // only this one is read: asked for every move
    return v.isObject() ? NotifierRule::fromJson(v.toObject()) : none;
}

void NotifierModule::saveRules(const QString& serverUid, const QMap<uint64, NotifierRule>& rules)
{
    QJsonObject section = prot::serverSection(serverUid, QStringLiteral("notifier"));
    const QJsonObject stored = section.value(QStringLiteral("rules")).toObject();
    QJsonObject o;
    for (auto it = rules.begin(); it != rules.end(); ++it)
        o.insert(QString::number(it.key()), keepUnknownKeys(stored.value(QString::number(it.key())).toObject(), it.value().toJson()));
    section[QStringLiteral("rules")] = o;  // replaced: a rule missing here was deleted
    prot::saveServerSection(serverUid, QStringLiteral("notifier"), section, false);
}

void NotifierModule::playSound(uint64 sch, const QString& file, bool joined)
{
    QString path = file;
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        char buf[1024] = {};
        if (ts3().getResourcesPath)
            ts3().getResourcesPath(buf, sizeof buf);
        path = QDir(QString::fromUtf8(buf))
                   .filePath(joined ? QStringLiteral("sound/default/neutral_switched_tocurrentchannel.wav")
                                    : QStringLiteral("sound/default/neutral_switched_awayfromcurrentchannel.wav"));
    }
    playSoundFile(sch, path);
}

void NotifierModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("notifier"), I18N_NOOP("Channel Notifier"), [] { return new NotifierPage; }});
}

QList<MenuItemSpec> NotifierModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Channel Notifier…"), QString(), false,
             [](uint64 sch, uint64 cid) { NotifierPage::openFor(sch, cid); }}};
}

void NotifierModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    for (auto it = seen_.begin(); it != seen_.end();)
        it = it.key().first == sch ? seen_.erase(it) : std::next(it);
    seeded_.remove(sch);
}

void NotifierModule::seed(uint64 sch)
{
    // Clients already there when I connected (or when the plugin started) never had a move event of their own.
    if (seeded_.contains(sch) || !Plugin::instance().state().connected(sch))
        return;
    seeded_.insert(sch);
    anyID* ids = nullptr;
    if (!ts3().getClientList || ts3().getClientList(sch, &ids) != ERROR_ok)
        return;
    for (const anyID* p = ids; *p; ++p)
        remember(sch, *p);
    ts3().freeMemory(ids);
}

void NotifierModule::remember(uint64 sch, anyID client)
{
    // only these two: this runs for everybody there after "subscribe to all channels"
    const ServerState& st = Plugin::instance().state();
    const QString nick = st.nickname(sch, client);
    if (!nick.isEmpty())
        seen_[{sch, client}] = {nick, st.uid(sch, client)};
}

void NotifierModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    seed(ev.sch);
    remember(ev.sch, ev.clientId);  // also when they leave: they may have changed their name meanwhile
    if (ev.kind != ClientMoveEvent::Subscription && ev.oldChannel != ev.newChannel)
        handleMove(ev);
    if (ev.newChannel == 0)
        seen_.remove({ev.sch, ev.clientId});  // left the server, or out of my view
}

void NotifierModule::handleMove(const ClientMoveEvent& ev)
{
    const QString serverUid = Plugin::instance().state().serverUid(ev.sch);
    const NotifierRule joined = rule(serverUid, ev.newChannel), left = rule(serverUid, ev.oldChannel);
    const bool joinRule = joined.enabled, leaveRule = left.enabled && left.onLeave;
    if (!joinRule && !leaveRule)
        return;  // the usual case: checked before anything costly
    // With several of my tabs on one server, one reports: the lowest tab that sees the channel (in it or subscribed).
    const auto reports = [&ev](uint64 channel) {
        QList<uint64> tabs = prot::tabsSeeing(ev.sch, channel);
        if (!tabs.contains(ev.sch))
            tabs << ev.sch;  // this tab got the event, so it sees the channel
        return enforcingTab(ev.sch, tabs);
    };
    if (joinRule && reports(ev.newChannel))
        notify(ev, ev.newChannel, joined, true);
    if (leaveRule && reports(ev.oldChannel))
        notify(ev, ev.oldChannel, left, false);
}

void NotifierModule::notify(const ClientMoveEvent& ev, uint64 channel, const NotifierRule& rule, bool joined)
{
    ServerState& st = Plugin::instance().state();
    const uint64 sch = ev.sch;
    const MyConnections conns = prot::myConnections();
    const auto known = seen_.value({sch, ev.clientId});
    const QString nick = known.first.isEmpty() ? QStringLiteral("Someone") : known.first;
    const QString uid = known.second;
    const bool isMe = ev.clientId == st.me(sch) || conns.isMyClient(sch, ev.clientId) || conns.isMyIdentity(sch, uid);
    // A client who was kicked or banned may already be unknown to TeamSpeak: the remembered UID still identifies them.
    const bool trusted = !uid.isEmpty() && prot::isTrusted(sch, ev.clientId, uid);
    // A client I moved (in or out), kicked or banned myself, from any of my tabs: I already know.
    const bool byInvoker = ev.kind == ClientMoveEvent::Moved || ev.kind == ClientMoveEvent::KickChannel || ev.kind == ClientMoveEvent::KickServer;
    const bool mine = prot::movedByMe(sch, ev.clientId, ev.newChannel, byInvoker ? ev.moverId : 0, conns);
    // "Not while I am in this channel": with any of my tabs (the one reporting may only be subscribed to it)
    const QList<uint64> myTabs = conns.sameServer(sch);
    const bool iAmThere = std::any_of(myTabs.cbegin(), myTabs.cend(), [&](uint64 tab) { return st.myChannel(tab) == channel; });
    if (!notifierApplies(rule, isMe, trusted, iAmThere, mine))
        return;
    const QString key = QStringLiteral("%1|%2|%3|%4").arg(sch).arg(channel).arg(joined ? 'j' : 'l').arg(uid.isEmpty() ? QString::number(ev.clientId) : uid);
    if (!cooldown_.allow(key, prot::nowMs()))
        return;

    const QString chName = prot::channelName(sch, channel);
    const QString who = known.first.isEmpty() ? i18n("Someone") : nick;
    const QString what = joined ? i18n("%1 joined %2.").arg(who, chName) : i18n("%1 left %2.").arg(who, chName);
    logInfo(id(), QStringLiteral("%1 %2 %3").arg(known.first.isEmpty() ? QStringLiteral("Someone") : nick, joined ? QStringLiteral("joined") : QStringLiteral("left"), chName));
    if (rule.chat)
        printToTab(sch, i18n("Notifier: %1").arg(what));
    if (rule.sound)
        playSound(sch, rule.soundFile, joined);
    if (rule.windows)
        showTrayMessage(QStringLiteral("DOA Plugin: %1").arg(st.serverName(sch)), what);
    if (joined && !st.isQuery(sch, ev.clientId))  // ServerQuery clients (bots) are never written to
        prot::sendNotify(this, I18N_NOOP("Channel Notifier"), sch, ev.clientId, rule.messageJoiner, {{QStringLiteral("nickname"), nick}, {QStringLiteral("channel"), chName}});
}

}  // namespace doa
