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
#include "modules/protection/anti_channel_join.h"

#include "core/hub.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/protection/guard_tabs.h"
#include "modules/protection/context.h"
#include "ui/anti_channel_join_page.h"
#include "ui/settings_window.h"

#include <QJsonObject>

namespace doa {

namespace {
QJsonObject storedRules(const QString& serverUid)
{
    return prot::serverSection(serverUid, QStringLiteral("antiChannelJoin")).value(QStringLiteral("rules")).toObject();
}
}  // namespace

QMap<uint64, GuardRule> AntiChannelJoinModule::rules(const QString& serverUid)
{
    QMap<uint64, GuardRule> out;
    const QJsonObject o = storedRules(serverUid);
    for (auto it = o.begin(); it != o.end(); ++it)
        out.insert(it.key().toULongLong(), GuardRule::fromJson(it.value().toObject()));
    return out;
}

GuardRule AntiChannelJoinModule::rule(const QString& serverUid, uint64 channel)
{
    const QJsonValue v = storedRules(serverUid).value(QString::number(channel));  // only this one is read: asked for every join
    return v.isObject() ? GuardRule::fromJson(v.toObject()) : GuardRule{};
}

GuardRule AntiChannelJoinModule::ruleOf(uint64 sch, uint64 channel) { return rule(Plugin::instance().state().serverUid(sch), channel); }

bool AntiChannelJoinModule::guards(const QString& serverUid, uint64 channel)
{
    return instance_ && instance_->enabled() && rule(serverUid, channel).enabled;
}

void AntiChannelJoinModule::saveRules(const QString& serverUid, const QMap<uint64, GuardRule>& rules)
{
    QJsonObject section = prot::serverSection(serverUid, QStringLiteral("antiChannelJoin"));
    const QJsonObject stored = section.value(QStringLiteral("rules")).toObject();
    QJsonObject o;
    for (auto it = rules.begin(); it != rules.end(); ++it)
        o.insert(QString::number(it.key()), keepUnknownKeys(stored.value(QString::number(it.key())).toObject(), it.value().toJson()));
    section[QStringLiteral("rules")] = o;  // replaced: a rule missing here was deleted
    prot::saveServerSection(serverUid, QStringLiteral("antiChannelJoin"), section, false);
}

void AntiChannelJoinModule::init()
{
    instance_ = this;
    SettingsWindow::registerPage({QStringLiteral("antichanneljoin"), I18N_NOOP("Anti Channel Join"), [] { return new AntiChannelJoinPage; }});
    // Rules switched off or changed away from "Mute", or somebody trusted now: lift the mutes they caused.
    const auto recheck = [this] { guard_.recheckMutes(ruleOf); };
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, recheck);
    connect(&Hub::instance(), &Hub::trustedClientChanged, this, recheck);
}

QList<MenuItemSpec> AntiChannelJoinModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CHANNEL, I18N_NOOP("Anti Channel Join…"), QString(), true,
             [](uint64 sch, uint64 cid) { AntiChannelJoinPage::openFor(sch, cid); }}};
}

void AntiChannelJoinModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED)
        guard_.forgetServer(sch);
}

void AntiChannelJoinModule::onClientUpdated(uint64 sch, anyID client) { guard_.clientUpdated(sch, client, ruleOf); }

void AntiChannelJoinModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    guard_.trackMove(ev);
    if (!ChannelGuard::isEntering(ev))
        return;
    ServerState& st = Plugin::instance().state();
    if (ev.clientId == st.me(ev.sch))
        return;
    const GuardRule r = rule(st.serverUid(ev.sch), ev.newChannel);
    if (!r.enabled)
        return;
    // With several of my tabs on one server, the lowest tab that sees the channel (in it or subscribed) moves, kicks
    // and messages; a local mute is applied on every tab (each connection has its own).
    QList<uint64> tabs = prot::tabsSeeing(ev.sch, ev.newChannel);
    if (!tabs.contains(ev.sch))
        tabs << ev.sch;  // this tab got the event, so it sees the channel
    guard_.handleJoin(ev, r, enforcingTab(ev.sch, tabs));
}

void AntiChannelJoinModule::shutdown()
{
    guard_.releaseAllMutes();  // plugin unloaded or TeamSpeak closing: nobody stays muted by us
}

}  // namespace doa
