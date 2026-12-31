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
#include "core/event_log.h"

#include "core/crash_guard.h"
#include "core/hub.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/protection/guard_tabs.h"
#include "modules/protection/context.h"

namespace doa::evlog {

namespace {
int g_listeners = 0;
bool g_talkWanted = false;
}

void addListener() { ++g_listeners; }
void removeListener() { g_listeners = std::max(0, g_listeners - 1); }
bool active() { return g_listeners > 0; }
void setTalkWanted(bool on) { g_talkWanted = on; }
bool talkWanted() { return g_talkWanted; }

void emitEvent(uint64 sch, const QString& type, const QString& text, bool perTab)
{
    if (!active() || prot::isForeignTab(sch))
        return;
    if (!g_talkWanted && type == QLatin1String("Talk"))
        return;  // switched off in the window: never kept (it would push the other rows out)
    if (!perTab && !prot::myConnections().isPrimary(sch))
        return;  // the same server event, seen by another of my tabs
    // this runs inside TeamSpeak's callbacks: an exception of the window must not leave through them
    CrashGuard::run(nullptr, "event log listener", [&] { emit Hub::instance().eventLogged(sch, type, text); });
}

void emitInChannels(uint64 sch, const QString& type, const QString& text, const QList<uint64>& channels, bool inside)
{
    if (!active())
        return;
    QList<uint64> tabs{sch};  // it got the event
    for (uint64 channel : channels)
        if (channel)
            tabs << (inside ? prot::tabsIn(sch, channel) : prot::tabsSeeing(sch, channel));
    if (enforcingTab(sch, tabs))
        emitEvent(sch, type, text, true);
}

QString clientName(uint64 sch, anyID client)
{
    const QString n = Plugin::instance().state().nickname(sch, client);
    return n.isEmpty() ? QStringLiteral("#%1").arg(client) : n;
}

QString channelLabel(uint64 sch, uint64 channel)
{
    const QString n = Plugin::instance().state().channel(sch, channel).name;
    return n.isEmpty() ? QStringLiteral("#%1").arg(channel) : n;
}

void logMove(const ClientMoveEvent& ev)
{
    if (!active() || ev.kind == ClientMoveEvent::Subscription)
        return;
    const QString who = clientName(ev.sch, ev.clientId);
    const QString from = channelLabel(ev.sch, ev.oldChannel), to = channelLabel(ev.sch, ev.newChannel);
    const QString why = ev.message.isEmpty() ? QString() : QStringLiteral(" (%1)").arg(ev.message);
    const auto log = [&ev](const QString& type, const QString& text) { emitInChannels(ev.sch, type, text, {ev.oldChannel, ev.newChannel}); };
    switch (ev.kind) {
    case ClientMoveEvent::Move:
        if (ev.oldChannel == 0)
            log(QStringLiteral("Connection"), i18n("%1 connected into %2").arg(who, to));
        else if (ev.newChannel == 0)
            log(QStringLiteral("Connection"), i18n("%1 disconnected%2").arg(who, why));
        else
            log(QStringLiteral("Move"), i18n("%1 switched from %2 to %3").arg(who, from, to));
        break;
    case ClientMoveEvent::Moved:
        log(QStringLiteral("Move"), i18n("%1 was moved from %2 to %3 by %4%5").arg(who, from, to, ev.moverName, why));
        break;
    case ClientMoveEvent::KickChannel:
        log(QStringLiteral("Kick/Ban"), i18n("%1 was kicked from %2 by %3%4").arg(who, from, ev.moverName, why));
        break;
    case ClientMoveEvent::KickServer:
        log(QStringLiteral("Kick/Ban"), i18n("%1 was removed from the server by %2%3").arg(who, ev.moverName, why));
        break;
    case ClientMoveEvent::Timeout:
        log(QStringLiteral("Connection"), i18n("%1 timed out").arg(who));
        break;
    case ClientMoveEvent::Subscription:
        break;
    }
}

}  // namespace doa::evlog
