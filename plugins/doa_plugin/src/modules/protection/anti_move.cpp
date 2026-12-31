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
#include "modules/protection/anti_move.h"

#include "core/logger.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/json_fields.h"
#include "logic/protection/anti_move_logic.h"
#include "modules/protection/auto_sender.h"
#include "modules/protection/context.h"
#include "ui/anti_move_page.h"
#include "ui/settings_window.h"

#include <QJsonArray>

namespace doa {

AntiMoveConfig AntiMoveModule::config() { return AntiMoveConfig::fromJson(prot::globalSection(QStringLiteral("antiMove"))); }

void AntiMoveModule::saveConfig(const AntiMoveConfig& c) { prot::saveGlobalSection(QStringLiteral("antiMove"), c.toJson()); }

QList<uint64> AntiMoveModule::allowedChannels(const QString& serverUid)
{
    QList<uint64> ids;
    for (const auto v : prot::serverSection(serverUid, QStringLiteral("antiMove")).value(QStringLiteral("allowedChannels")).toArray())
        if (const uint64 id = jsonId(v))
            ids << id;
    return ids;
}

void AntiMoveModule::saveAllowedChannels(const QString& serverUid, const QList<uint64>& ids)
{
    QJsonArray arr;
    for (uint64 id : ids)
        arr.append(static_cast<double>(id));
    QJsonObject o = prot::serverSection(serverUid, QStringLiteral("antiMove"));
    o[QStringLiteral("allowedChannels")] = arr;
    prot::saveServerSection(serverUid, QStringLiteral("antiMove"), o);
}

void AntiMoveModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("antimove"), I18N_NOOP("Anti Move"), [] { return new AntiMovePage; }});
}

QList<MenuItemSpec> AntiMoveModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Anti Move…"), I18N_NOOP("Protection"), false,
             [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("antimove")); }}};
}

void AntiMoveModule::onClientMove(const ClientMoveEvent& ev)
{
    if (prot::isForeignTab(ev.sch))
        return;
    const bool kicked = ev.kind == ClientMoveEvent::KickChannel;
    ServerState& st = Plugin::instance().state();
    const anyID me = st.me(ev.sch);
    if (ev.clientId != me)
        return;
    const Open open = returning_.take(ev.sch);  // I am somewhere else now: that return is over, a new one may begin below
    if (ev.kind != ClientMoveEvent::Moved && !kicked)
        return;
    if (ev.moverId == me || ev.oldChannel == 0 || ev.newChannel == 0)
        return;
    if (ev.moverId == 0)
        return;  // the server itself (e.g. my channel was deleted), not a person
    const AntiMoveConfig cfg = config();
    if (!cfg.enabled)
        return;
    const uint64 home = open.home && open.movedTo == ev.oldChannel ? open.home : ev.oldChannel;
    if (ev.newChannel == home)
        return;  // put back before my own return
    if (!prot::channelExists(ev.sch, home))
        return;  // my channel is gone (deleted): nothing to go back to
    const QString serverUid = st.serverUid(ev.sch);
    AntiMoveFacts f;
    f.movedMe = true;
    f.kicked = kicked;
    f.moverIsMine = prot::myConnections().isMyClient(ev.sch, ev.moverId);  // another of my own tabs
    f.scopeApplies = cfg.scope.appliesTo(serverUid);
    // The mover may sit in a channel I am not subscribed to: the event's UID still identifies them.
    f.moverTrusted = ev.moverId && prot::isTrusted(ev.sch, ev.moverId, ev.moverUid);
    f.toAllowedChannel = allowedChannels(serverUid).contains(ev.newChannel);
    if (!antiMoveShouldReturn(cfg, f))
        return;

    const uint64 sch = ev.sch;
    const qint64 now = prot::nowMs();
    switch (brake_.onReturn(QString::number(sch), now)) {
    case AntiMoveBrake::Return:
        break;
    case AntiMoveBrake::PausedNow:
        printToTab(sch, i18n("Anti Move: you were moved away more than 3 times in 30 seconds (by %1). Another bot or plugin "
                             "seems to move you back; Anti Move pauses on this server for 2 minutes.")
                            .arg(ev.moverName));
        logInfo(id(), QStringLiteral("Paused for 2 minutes (moved again and again, last by %1)").arg(ev.moverName));
        return;
    case AntiMoveBrake::Paused:
        return;
    }

    const uint64 movedTo = ev.newChannel;
    returning_.insert(sch, {home, movedTo});
    const QString homeName = prot::channelName(sch, home);
    // ahead of other automatic commands; only while I am still where I was moved to
    AutoSender::instance().send(
        this, sch,
        [sch, home, movedTo](const QByteArray& rc) {
            ServerState& s = Plugin::instance().state();
            if (s.myChannel(sch) != movedTo)
                return kAutoSkipped;  // I moved on myself meanwhile
            return Plugin::instance().api().move(sch, s.me(sch), home, QString(), rc);
        },
        [this, sch, homeName, movedTo](unsigned error, const QString& message) {
            if (returning_.value(sch).movedTo == movedTo)
                returning_.remove(sch);
            if (error == ERROR_ok || error == ERROR_channel_already_in || error == ERROR_channel_invalid_id)
                return;  // back, or the channel was deleted in the meantime
            if (errorLimit_.allow(QString::number(sch) + QLatin1Char('|') + message, prot::nowMs()))
                printToTab(sch, i18n("Anti Move: could not return to %1: %2").arg(homeName, message));
        },
        true);
    logInfo(id(), QStringLiteral("Returning to %1 (moved by %2)").arg(homeName, ev.moverName));
    // No notice to ServerQuery clients (bots), nor to a mover I cannot see (most often a ServerQuery client too).
    const ClientInfo mover = st.client(sch, ev.moverId);
    const bool canTell = !mover.nickname.isEmpty() && !mover.isQuery;
    if (canTell && notifyLimit_.allow(ev.moverUid.isEmpty() ? QString::number(ev.moverId) : ev.moverUid, now))
        prot::sendNotify(this, I18N_NOOP("Anti Move"), sch, ev.moverId, cfg.notifyMover,
                         {{QStringLiteral("mover"), ev.moverName}, {QStringLiteral("nickname"), ev.moverName}, {QStringLiteral("channel"), homeName}});
}

void AntiMoveModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    brake_.reset(QString::number(sch));
    returning_.remove(sch);
}

}  // namespace doa

namespace doa {

QList<HotkeySpec> AntiMoveModule::hotkeys() const { return {{QStringLiteral("doa_anti_move"), I18N_NOOP("DOA Plugin: Anti Move settings")}}; }

void AntiMoveModule::onHotkey(const QString& keyword)
{
    if (keyword == QLatin1String("doa_anti_move"))
        SettingsWindow::showPage(QStringLiteral("antimove"));
}

}  // namespace doa
