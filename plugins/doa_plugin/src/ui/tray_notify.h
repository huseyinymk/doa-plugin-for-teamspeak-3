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

#include <QString>

namespace doa {

// Windows notification through TeamSpeak's own tray icon; if TeamSpeak has none visible, a DOA tray icon is shown
// for the notification (owned by runtimeParent(), so it is gone when the plugin unloads).
void showTrayMessage(const QString& title, const QString& text);

// TeamSpeak's own tray icon is shown (e.g. its main window is hidden in the tray, not closed).
bool teamSpeakTrayIconVisible();

// Plays one of TeamSpeak's own sounds (sound/default/<file> in its resources folder) on that server tab.
void playTeamSpeakSound(uint64 sch, const QString& file);
// Plays a wave file on that server tab; a failure is logged.
void playSoundFile(uint64 sch, const QString& path);

}  // namespace doa
