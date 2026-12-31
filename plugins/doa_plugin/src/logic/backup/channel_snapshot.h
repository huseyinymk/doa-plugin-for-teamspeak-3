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
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace doa {

// One channel permission as the server reports it (requestChannelPermList).
struct ChannelPerm {
    unsigned id = 0;
    int value = 0;
    bool negated = false, skip = false;
    bool operator==(const ChannelPerm& o) const { return id == o.id && value == o.value && negated == o.negated && skip == o.skip; }
};

// Everything needed to create a channel again: its variables, description and permissions.
struct ChannelSnapshot {
    uint64 id = 0, parent = 0, order = 0;  // order = the channel this one is shown below (0 = first)
    QString name, topic, description, phonetic;
    bool permanent = false, semiPermanent = false, password = false;
    bool maxUnlimited = true, familyUnlimited = true, familyInherited = false;
    int codec = 4, quality = 6, maxClients = -1, maxFamilyClients = -1, neededTalkPower = 0, deleteDelay = 0;
    int latencyFactor = 1;      // deprecated codec setting, 1..10 (kept in the copy; a plugin cannot set it on a channel)
    int codecUnencrypted = -1;  // voice not encrypted: 1/0, -1 = not known (copies made before 0.7)
    QString bannerUrl;          // channel banner image
    int bannerMode = 0;
    qint64 iconId = 0;
    QList<ChannelPerm> perms;
    bool permsKnown = false;  // false: the permission list could not be read (no permission)
    QDateTime taken;
    QStringList occupants;  // UIDs of the clients inside when it was deleted

    // Set when it moves to the "deleted" list.
    QDateTime deletedAt;
    QString deletedBy;
    QString path;   // "Parent / Channel" when it was deleted
    QString batch;  // id of the Delete All Channels run that deleted it, else empty

    QJsonObject toJson() const;
    static ChannelSnapshot fromJson(const QJsonObject& o);
};

// Two copies of an existing channel that differ in nothing but the time they were taken (then nothing is written).
bool sameCopy(const ChannelSnapshot& a, const ChannelSnapshot& b);

}  // namespace doa
