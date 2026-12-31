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

#include <functional>

class QObject;

namespace doa {

// Brings the server tab of `sch` to the front (TeamSpeak's "ServerViewManager" tab widget). TeamSpeak follows a tab
// change from its event loop, so finding the tab takes a moment: the call returns at once and runs nothing else under
// its caller (no nested event loop); `done` gets whether the tab was found, always after this call returned and only
// while `context` lives. A newer call replaces one still looking (its `done` never comes).
void activateServerTab(uint64 sch, QObject* context, std::function<void(bool found)> done);

}  // namespace doa
