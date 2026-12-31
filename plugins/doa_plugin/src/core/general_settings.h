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

#include "core/settings_store.h"
#include "teamspeak/public_definitions.h"

namespace doa {

// "General Options" values. Global: global.json["general"]; per server: channelBanGroupId.
struct GeneralSettings {
    bool floodProtection = false;  // default: send immediately
    int floodIntervalMs = 300;
    bool updateCheck = true;  // look for a new version once a day
    QString language;  // a code of languages() (logic/i18n.h); empty: the language of Windows

    static GeneralSettings load(const SettingsStore& s);
    void save(SettingsStore& s) const;

    static uint64 channelBanGroup(const SettingsStore& s, const QString& serverUid);
    static void setChannelBanGroup(SettingsStore& s, const QString& serverUid, uint64 groupId);
};

}  // namespace doa
