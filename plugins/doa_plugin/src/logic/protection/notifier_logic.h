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

// Whether a Channel Notifier rule reports a client joining/leaving its channel. Moves I made myself are not news.
inline bool notifierApplies(const NotifierRule& r, bool clientIsMe, bool trusted, bool iAmInChannel, bool movedByMe = false)
{
    if (!r.enabled || clientIsMe || movedByMe)
        return false;
    if (r.skipWhenInChannel && iAmInChannel)
        return false;
    return !(r.exemptTrusted && trusted);
}

}  // namespace doa
