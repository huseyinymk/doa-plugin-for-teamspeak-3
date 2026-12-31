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
#include "modules/protection/stay_away.h"

#include "core/hub.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/protection/guard_decision.h"
#include "logic/protection/guard_tabs.h"
#include "modules/protection/anti_channel_join.h"
#include "modules/protection/context.h"
#include "modules/away/away_module.h"
#include "ui/settings_window.h"
#include "ui/stay_away_page.h"

namespace doa {

StayAwayConfig StayAwayModule::config() { return StayAwayConfig::fromJson(prot::globalSection(QStringLiteral("stayAway"))); }

void StayAwayModule::saveConfig(const StayAwayConfig& c) { prot::saveGlobalSection(QStringLiteral("stayAway"), c.toJson()); }

void StayAwayModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("stayaway"), I18N_NOOP("Stay Away"), [] { return new StayAwayPage; }});
    const auto recheck = [this] { guard_.recheckMutes(ruleOf); };
    connect(&Hub::instance(), &Hub::protectionSettingsChanged, this, recheck);
    connect(&Hub::instance(), &Hub::trustedClientChanged, this, recheck);
}

GuardRule StayAwayModule::ruleOf(uint64 sch, uint64 channel)
{
    // cheap checks first: this runs for every join on the server
    const StayAwayConfig c = config();
    GuardRule r = c.rule;
    r.enabled = false;
    if (!c.enabled || channel != Plugin::instance().state().myChannel(sch))
        return r;
    const QString serverUid = Plugin::instance().state().serverUid(sch);
    r.enabled = c.scope.appliesTo(serverUid)
                && stayAwayGuards(channel, prot::defaultChannel(sch))          // not the default channel: everyone arrives there
                && channel != AwayModule::afkChannel(serverUid)                // others are away in it too, and Away moves me there
                && !AntiChannelJoinModule::guards(serverUid, channel);         // the channel's own rule takes precedence
    return r;
}

void StayAwayModule::shutdown()
{
    guard_.releaseAllMutes();  // plugin unloaded or TeamSpeak closing: nobody stays muted by us
}

QList<MenuItemSpec> StayAwayModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Stay Away…"), I18N_NOOP("Protection"), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("stayaway")); }}};
}

void StayAwayModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status == STATUS_DISCONNECTED)
        guard_.forgetServer(sch);
}

void StayAwayModule::onClientUpdated(uint64 sch, anyID client) { guard_.clientUpdated(sch, client, ruleOf); }

void StayAwayModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    guard_.trackMove(ev);
    if (ev.clientId == Plugin::instance().state().me(ev.sch)) {
        // I left: the old channel is no longer guarded, lift the mutes it caused.
        if (ev.newChannel != ev.oldChannel)
            guard_.releaseMutes(ev.sch, ev.oldChannel);
        return;
    }
    if (!ChannelGuard::isEntering(ev))
        return;
    const GuardRule r = ruleOf(ev.sch, ev.newChannel);
    if (!r.enabled)
        return;
    // Several of my tabs in this channel: the lowest one moves / kicks / messages, every one mutes locally.
    guard_.handleJoin(ev, r, enforcingTab(ev.sch, prot::tabsIn(ev.sch, ev.newChannel)));
}

}  // namespace doa

namespace doa {

QList<HotkeySpec> StayAwayModule::hotkeys() const { return {{QStringLiteral("doa_stay_away"), I18N_NOOP("DOA Plugin: Stay Away settings")}}; }

void StayAwayModule::onHotkey(const QString& keyword)
{
    if (keyword == QLatin1String("doa_stay_away"))
        SettingsWindow::showPage(QStringLiteral("stayaway"));
}

}  // namespace doa
