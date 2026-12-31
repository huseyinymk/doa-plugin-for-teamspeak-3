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
#include "core/general_settings.h"

#include "logic/json_fields.h"

#include <QJsonObject>
#include <algorithm>

namespace doa {

GeneralSettings GeneralSettings::load(const SettingsStore& s)
{
    GeneralSettings g;
    const QJsonObject o = s.global().value(QStringLiteral("general")).toObject();
    g.floodProtection = o.value(QStringLiteral("floodProtection")).toBool(false);
    g.floodIntervalMs = std::clamp(o.value(QStringLiteral("floodIntervalMs")).toInt(300), 100, 5000);
    g.updateCheck = o.value(QStringLiteral("updateCheck")).toBool(true);
    g.language = o.value(QStringLiteral("language")).toString();
    return g;
}

void GeneralSettings::save(SettingsStore& s) const
{
    QJsonObject global = s.global();
    QJsonObject o = global.value(QStringLiteral("general")).toObject();
    o[QStringLiteral("floodProtection")] = floodProtection;
    o[QStringLiteral("floodIntervalMs")] = std::clamp(floodIntervalMs, 100, 5000);
    o[QStringLiteral("updateCheck")] = updateCheck;
    o[QStringLiteral("language")] = language;
    global[QStringLiteral("general")] = o;
    s.setGlobal(global);
    s.save();
}

uint64 GeneralSettings::channelBanGroup(const SettingsStore& s, const QString& serverUid)
{
    return jsonId(s.server(serverUid).value(QStringLiteral("channelBanGroupId")));
}

void GeneralSettings::setChannelBanGroup(SettingsStore& s, const QString& serverUid, uint64 groupId)
{
    QJsonObject o = s.server(serverUid);
    o[QStringLiteral("channelBanGroupId")] = static_cast<double>(groupId);
    s.setServer(serverUid, o);
    s.save();
}

}  // namespace doa
