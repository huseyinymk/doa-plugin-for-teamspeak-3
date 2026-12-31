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

#include <QList>

#include "teamspeak/public_definitions.h"

namespace doa {

// A group list page shows only the groups TeamSpeak has sent so far. What it writes back: the ticked groups, plus
// the stored ones it never showed (they must not be dropped because the list was incomplete).
inline QList<uint64> mergeShownGroups(const QList<uint64>& stored, const QList<uint64>& shown, const QList<uint64>& checked)
{
    QList<uint64> out = checked;
    for (uint64 id : stored)
        if (!shown.contains(id) && !out.contains(id))
            out << id;
    return out;
}

}  // namespace doa