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

#include "core/server_state.h"

#include <QList>
#include <QString>

namespace doa {

// Other connections on the server with my identity (a timed-out ghost, another PC): clients with my UID that are not
// one of my tabs here and not ServerQuery logins.
QList<anyID> oldSelves(const QList<ClientInfo>& clients, const QString& myUid, const QList<anyID>& myTabs);

// The ghosts that may really be kicked now: old selves (above) that were already there when my tab became established
// (`before`: id + nickname at that moment) and still have the same id, UID and nickname. A connection that came after
// mine, or an id that now belongs to someone else, is never kicked.
QList<anyID> confirmedGhosts(const QList<QPair<anyID, QString>>& before, const QList<ClientInfo>& now, const QString& myUid, const QList<anyID>& myTabs);

// TeamSpeak appends a number when my nickname is in use ("Name" -> "Name1"). Returns the wanted nickname when
// `current` is `wanted` + digits, else empty (nothing to restore).
QString restoredNickname(const QString& current, const QString& wanted);

}  // namespace doa
