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
#include "logic/backup/channel_snapshot.h"

#include "logic/json_fields.h"

#include <QJsonArray>

#include <algorithm>
#include <tuple>

namespace doa {

namespace {
QString id64(uint64 v) { return QString::number(v); }
uint64 toId(const QJsonValue& v) { return jsonId(v); }
QString when(const QDateTime& t) { return timeToJson(t); }
}  // namespace

QJsonObject ChannelSnapshot::toJson() const
{
    QJsonObject o{
        {QStringLiteral("id"), id64(id)},
        {QStringLiteral("parent"), id64(parent)},
        {QStringLiteral("order"), id64(order)},
        {QStringLiteral("name"), name},
        {QStringLiteral("topic"), topic},
        {QStringLiteral("description"), description},
        {QStringLiteral("phonetic"), phonetic},
        {QStringLiteral("permanent"), permanent},
        {QStringLiteral("semiPermanent"), semiPermanent},
        {QStringLiteral("password"), password},
        {QStringLiteral("maxUnlimited"), maxUnlimited},
        {QStringLiteral("familyUnlimited"), familyUnlimited},
        {QStringLiteral("familyInherited"), familyInherited},
        {QStringLiteral("codec"), codec},
        {QStringLiteral("quality"), quality},
        {QStringLiteral("maxClients"), maxClients},
        {QStringLiteral("maxFamilyClients"), maxFamilyClients},
        {QStringLiteral("neededTalkPower"), neededTalkPower},
        {QStringLiteral("deleteDelay"), deleteDelay},
        {QStringLiteral("latencyFactor"), latencyFactor},
        {QStringLiteral("codecUnencrypted"), codecUnencrypted},
        {QStringLiteral("bannerUrl"), bannerUrl},
        {QStringLiteral("bannerMode"), bannerMode},
        {QStringLiteral("iconId"), QString::number(iconId)},
        {QStringLiteral("permsKnown"), permsKnown},
        {QStringLiteral("taken"), when(taken)},
    };
    QJsonArray p;
    for (const ChannelPerm& x : perms)
        p.append(QJsonArray{static_cast<double>(x.id), x.value, x.negated, x.skip});
    o.insert(QStringLiteral("perms"), p);
    if (!occupants.isEmpty())
        o.insert(QStringLiteral("occupants"), QJsonArray::fromStringList(occupants));
    if (deletedAt.isValid()) {
        o.insert(QStringLiteral("deletedAt"), when(deletedAt));
        o.insert(QStringLiteral("deletedBy"), deletedBy);
        o.insert(QStringLiteral("path"), path);
        if (!batch.isEmpty())
            o.insert(QStringLiteral("batch"), batch);
    }
    return o;
}

ChannelSnapshot ChannelSnapshot::fromJson(const QJsonObject& o)
{
    ChannelSnapshot s;
    s.id = toId(o.value(QStringLiteral("id")));
    s.parent = toId(o.value(QStringLiteral("parent")));
    s.order = toId(o.value(QStringLiteral("order")));
    s.name = o.value(QStringLiteral("name")).toString();
    s.topic = o.value(QStringLiteral("topic")).toString();
    s.description = o.value(QStringLiteral("description")).toString();
    s.phonetic = o.value(QStringLiteral("phonetic")).toString();
    s.permanent = o.value(QStringLiteral("permanent")).toBool();
    s.semiPermanent = o.value(QStringLiteral("semiPermanent")).toBool();
    s.password = o.value(QStringLiteral("password")).toBool();
    s.maxUnlimited = o.value(QStringLiteral("maxUnlimited")).toBool(true);
    s.familyUnlimited = o.value(QStringLiteral("familyUnlimited")).toBool(true);
    s.familyInherited = o.value(QStringLiteral("familyInherited")).toBool();
    s.codec = std::clamp(o.value(QStringLiteral("codec")).toInt(4), 0, 5);
    s.quality = std::clamp(o.value(QStringLiteral("quality")).toInt(6), 0, 10);
    s.maxClients = o.value(QStringLiteral("maxClients")).toInt(-1);
    s.maxFamilyClients = o.value(QStringLiteral("maxFamilyClients")).toInt(-1);
    s.neededTalkPower = o.value(QStringLiteral("neededTalkPower")).toInt();
    s.deleteDelay = o.value(QStringLiteral("deleteDelay")).toInt();
    s.latencyFactor = std::clamp(o.value(QStringLiteral("latencyFactor")).toInt(1), 1, 10);
    s.codecUnencrypted = std::clamp(o.value(QStringLiteral("codecUnencrypted")).toInt(-1), -1, 1);
    s.bannerUrl = o.value(QStringLiteral("bannerUrl")).toString();
    s.bannerMode = std::clamp(o.value(QStringLiteral("bannerMode")).toInt(), 0, 2);
    s.iconId = o.value(QStringLiteral("iconId")).toString().toLongLong();
    s.permsKnown = o.value(QStringLiteral("permsKnown")).toBool();
    s.taken = timeFromJson(o.value(QStringLiteral("taken")));
    for (const QJsonValue& v : o.value(QStringLiteral("perms")).toArray()) {
        const QJsonArray a = v.toArray();
        const uint64 id = a.size() < 4 ? 0 : jsonId(a.at(0));
        if (id == 0 || id > 0xFFFFFFFFu)
            continue;
        s.perms.append({static_cast<unsigned>(id), a.at(1).toInt(), a.at(2).toBool(), a.at(3).toBool()});
    }
    for (const QJsonValue& v : o.value(QStringLiteral("occupants")).toArray())
        s.occupants.append(v.toString());
    s.deletedAt = timeFromJson(o.value(QStringLiteral("deletedAt")));
    s.deletedBy = o.value(QStringLiteral("deletedBy")).toString();
    s.path = o.value(QStringLiteral("path")).toString();
    s.batch = o.value(QStringLiteral("batch")).toString();
    return s;
}

bool sameCopy(const ChannelSnapshot& a, const ChannelSnapshot& b)
{
    const auto values = [](const ChannelSnapshot& s) {
        return std::tie(s.id, s.parent, s.order, s.name, s.topic, s.description, s.phonetic, s.permanent, s.semiPermanent, s.password, s.maxUnlimited,
                        s.familyUnlimited, s.familyInherited, s.codec, s.quality, s.maxClients, s.maxFamilyClients, s.neededTalkPower, s.deleteDelay,
                        s.latencyFactor, s.codecUnencrypted, s.bannerUrl, s.bannerMode, s.iconId, s.perms, s.permsKnown);
    };
    return values(a) == values(b);
}

}  // namespace doa
