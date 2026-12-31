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
#pragma once

#include "core/plugin.h"
#include "logic/protection/configs.h"

#include <QHash>
#include <QJsonObject>
#include <QString>

namespace doa::prot {

qint64 nowMs();
QString channelName(uint64 sch, uint64 cid);
uint64 defaultChannel(uint64 sch);
QString myNick(uint64 sch);
// The channel is in this tab's channel tree (ServerState::channel() answers for any id).
bool channelExists(uint64 sch, uint64 cid);

// Trusted List check for another client (by UID / groups on this server).
bool isTrusted(uint64 sch, anyID client, const QString& uidHint = QString());

// The client id belongs to somebody else by now. An id this tab knows nothing about may still be theirs: they left, or
// they are in a channel this tab does not see.
bool someoneElse(uint64 sch, anyID client, const QString& uid);

// Sends the poke/private message of `a` (if enabled) with placeholders filled, through the AutoSender of module
// `owner` (paced, flood-safe). Poke text is cut to 100 chars. A failure is reported as "<label>: could not …" in the
// tab's chat, at most once a minute per error. Not sent when the client ID belongs to someone else by then.
void sendNotify(Module* owner, const QString& label, uint64 sch, anyID to, const NotifyAction& a, const QHash<QString, QString>& vars);

// My tabs on the server of `sch` that see `channel` (I am in it or subscribed to it), for "only one of my tabs acts".
QList<uint64> tabsSeeing(uint64 sch, uint64 channel);
// Those of my tabs on the server of `sch` that are in that channel.
QList<uint64> tabsIn(uint64 sch, uint64 channel);

// global.json sections and server-file sections.
QJsonObject globalSection(const QString& key);
QJsonObject serverSection(const QString& serverUid, const QString& key);
// keepUnknown = false: `value` replaces the section (for maps such as channel rules or saved logins, where a missing key
// means deleted); start from the stored section then, so that keys of a newer version stay.
void saveGlobalSection(const QString& key, const QJsonObject& value, bool keepUnknown = true);
void saveServerSection(const QString& serverUid, const QString& key, const QJsonObject& value, bool keepUnknown = true);

}  // namespace doa::prot

#include "logic/protection/my_connections.h"

namespace doa::prot {

// Snapshot of my open server tabs (for "is this move/client mine" checks across tabs on the same server).
MyConnections myConnections();

// The move of `client` into `channel` was made by me: by one of my tabs (`mover`), or recently through this plugin from any of my tabs.
bool movedByMe(uint64 sch, anyID client, uint64 channel, anyID mover, const MyConnections& conns);

}  // namespace doa::prot

namespace doa::prot {

// Test seam: tabs listed in the application property "doa_foreign_tabs" (set only by the dev testkit for its bot tabs)
// are treated as other people's connections: no protection runs there and they are not "my tabs".
bool isForeignTab(uint64 sch);

}  // namespace doa::prot
