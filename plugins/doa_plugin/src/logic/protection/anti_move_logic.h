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

#include "logic/protection/configs.h"

namespace doa {

// What Anti Move knows about one move of my own client.
struct AntiMoveFacts {
    bool movedMe = false;           // I was moved (Moved event) or kicked from the channel (kicked = true)
    bool kicked = false;            // channel kick
    bool moverIsMine = false;       // the mover is me or another of my tabs on this server
    bool scopeApplies = false;      // the module is active on this server
    bool moverTrusted = false;      // the mover is on the Trusted List
    bool toAllowedChannel = false;  // the new channel is one of this server's allowed channels
};

// True = move me back to where I was.
inline bool antiMoveShouldReturn(const AntiMoveConfig& c, const AntiMoveFacts& f)
{
    if (!c.enabled || !f.movedMe || f.moverIsMine || !f.scopeApplies)
        return false;
    if (f.kicked && !c.returnOnChannelKick)
        return false;
    if (c.exemptTrusted && f.moverTrusted)
        return false;
    return !f.toAllowedChannel;
}

}  // namespace doa
