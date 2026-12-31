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

#include "teamspeak/public_definitions.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace doa {

// A Find Client result: online on one of my servers (sch, channel) or only seen before (lastSeen).
struct FoundClient {
    uint64 sch = 0;
    QString serverName, channelName, nickname, uid;
    bool online = false;
    QDateTime lastSeen;
};

// Matches `text` against nicknames (case-insensitive, Turkish aware, any part) and UIDs (start, case-sensitive).
// Online matches come first (one row per server they are on), also for someone online whose earlier nickname matches;
// "seen before" rows only for UIDs not online anywhere,
// one per UID (the most recent).
QList<FoundClient> findClients(const QString& text, const QList<FoundClient>& online, const QList<FoundClient>& seen);

}  // namespace doa
