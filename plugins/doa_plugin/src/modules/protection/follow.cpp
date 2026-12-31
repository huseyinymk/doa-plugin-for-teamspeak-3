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
#include "modules/protection/follow.h"

#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"

#include <algorithm>

namespace doa {

QList<MenuItemSpec> FollowModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Follow / Unfollow"), QString(), true,
             [this](uint64 sch, uint64 client) { toggle(sch, static_cast<anyID>(client)); }}};
}

void FollowModule::toggle(uint64 sch, anyID client)
{
    ServerState& st = Plugin::instance().state();
    if (client == st.me(sch)) {
        printToTab(sch, i18n("You cannot follow yourself."));
        return;
    }
    const auto it = follows_.find(sch);
    if (it != follows_.end() && it->state.target == client) {
        stop(sch, QString());
        return;
    }
    const ClientInfo c = st.client(sch, client);
    if (it != follows_.end())
        printToTab(sch, i18n("Stopped following %1.").arg(it->nick));
    QList<uint64> heading;  // still on my way after the last one: arriving there is no move of mine
    for (const Move& m : std::as_const(pending_))
        if (m.sch == sch)
            heading << m.channel;
    follows_[sch] = {FollowState{client, heading}, c.nickname};
    printToTab(sch, i18n("Following %1. Move yourself to stop.").arg(c.nickname));
    logInfo(id(), QStringLiteral("Following %1").arg(c.nickname));
    if (c.channel && c.channel != (heading.isEmpty() ? st.myChannel(sch) : heading.last()))
        moveMe(sch, c.channel);
}

void FollowModule::moveMe(uint64 sch, uint64 channel)
{
    follows_[sch].state.heading << channel;
    IServerApi& api = Plugin::instance().api();
    const QByteArray rc = api.createReturnCode();
    pending_.append({QString::fromUtf8(rc), sch, channel});
    if (api.move(sch, Plugin::instance().state().me(sch), channel, QString(), rc) != ERROR_ok) {
        pending_.removeLast();  // not sent: no answer will come
        follows_[sch].state.heading.removeOne(channel);
    }
}

void FollowModule::stop(uint64 sch, const QString& reason)
{
    const auto it = follows_.find(sch);
    if (it == follows_.end())
        return;
    printToTab(sch, reason.isEmpty() ? i18n("Stopped following %1.").arg(it->nick)
                                     : i18n("Stopped following %1: %2.").arg(it->nick, i18n(reason)));
    logInfo(id(), QStringLiteral("Stopped following %1 %2").arg(it->nick, reason));
    follows_.erase(it);
}

void FollowModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    follows_.remove(sch);
    // no answer comes for a closed connection
    pending_.erase(std::remove_if(pending_.begin(), pending_.end(), [sch](const Move& m) { return m.sch == sch; }), pending_.end());
}

void FollowModule::onClientMove(const ClientMoveEvent& ev)
{
    const auto it = follows_.find(ev.sch);
    if (it == follows_.end())
        return;
    ServerState& st = Plugin::instance().state();
    const bool moverIsMyTab = prot::myConnections().isMyClient(ev.sch, ev.moverId);
    const FollowStep step = followStep(it->state, ev, st.me(ev.sch), st.myChannel(ev.sch), moverIsMyTab);
    if (step.kind == FollowStep::MoveMe)
        moveMe(ev.sch, step.channel);
    else if (step.kind == FollowStep::Stop)
        stop(ev.sch, step.reason);
}

void FollowModule::onServerError(const ServerErrorEvent& ev)
{
    const auto p = std::find_if(pending_.begin(), pending_.end(), [&ev](const Move& m) { return m.rc == ev.returnCode; });
    if (p == pending_.end())
        return;
    const uint64 sch = p->sch, channel = p->channel;
    pending_.erase(p);
    if (ev.error == ERROR_ok)
        return;
    const auto it = follows_.find(sch);
    if (it == follows_.end())
        return;
    it->state.heading.removeOne(channel);
    printToTab(sch, i18n("Follow: cannot enter %1 (%2). Still following %3.").arg(prot::channelName(sch, channel), ev.message, it->nick));
}

}  // namespace doa
