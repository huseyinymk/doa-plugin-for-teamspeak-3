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

#include "core/module.h"

#include <QString>

// Event Log feed: TeamSpeak events as readable lines, emitted (Hub::eventLogged) only while an Event Log window is
// open, so nothing is formatted or kept otherwise.
namespace doa::evlog {

void addListener();
void removeListener();
bool active();
// "Talk" rows are by far the most frequent: they are made only while the window shows them.
void setTalkWanted(bool on);
bool talkWanted();

// Server-wide events (channels, server updates) reach every tab I have on that server: they are logged from one tab
// only. Events addressed to a tab (pokes, private messages, errors, my connection) use perTab = true.
void emitEvent(uint64 sch, const QString& type, const QString& text, bool perTab = false);
// Events in a channel reach only the tabs that see it (moves, client updates) or, with `inside`, only the tabs in it
// (channel messages, talking): the lowest of them logs it.
void emitInChannels(uint64 sch, const QString& type, const QString& text, const QList<uint64>& channels, bool inside = false);

// Helpers for the callers (names from ServerState; "#id" when unknown).
QString clientName(uint64 sch, anyID client);
QString channelLabel(uint64 sch, uint64 channel);
void logMove(const ClientMoveEvent& ev);

}  // namespace doa::evlog
