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

#include "logic/bans/ban_entry.h"

#include <QJsonArray>
#include <QList>

#include <optional>

namespace doa {

// "permanent", "expired" or the time left ("1h 0m").
QString banRemaining(const BanEntry& b, qint64 nowSecs);

// Duration for a changed copy of the ban (TeamSpeak cannot edit a ban: it is added again): the time left, so editing
// the reason does not extend it. 0 stays permanent; an already expired ban gets one minute. Never more than the ban's own
// duration (`created` is the server's clock, which may be ahead of this PC's).
uint64 remainingDuration(const BanEntry& b, qint64 nowSecs);

// What the search looks through (IP, name, UID, myTeamSpeak ID, reason, invoker, last nickname), folded with
// searchFold: a ban matches when this contains the folded filter. Kept per ban: folding at every keystroke is slow.
QString banSearchText(const BanEntry& b);

// A myTeamSpeak ID as servers take it in a ban: the base64 text of 32 bytes (surrounding spaces ignored).
bool isValidMytsid(const QString& text);

// Export for another server: ip, name, uid, reason and the absolute end ("expires", 0 = permanent).
QJsonArray exportBans(const QList<BanEntry>& bans, qint64 nowSecs);

struct ImportPlan {
    QList<BanEntry> add;  // created = now, duration = time left now (0 = permanent)
    int duplicates = 0;   // the same ip/name/uid ban already exists here
    int expired = 0;      // ended since the export
    int invalid = 0;      // no readable "expires" (skipped)
};
ImportPlan planImport(const QJsonArray& in, const QList<BanEntry>& existing, qint64 nowSecs);

// The bans of an export file; nullopt (and why in *error) when it is not one (not JSON, not a list).
std::optional<QJsonArray> parseBanExport(const QByteArray& data, QString* error);

}  // namespace doa
