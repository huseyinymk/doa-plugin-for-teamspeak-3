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
#include "logic/tools/multi_select.h"

namespace doa {

SelectionMap mapSelection(const QList<SelectedRow>& rows, const QHash<anyID, KnownClient>& known, anyID me)
{
    SelectionMap out;
    for (const SelectedRow& r : rows) {
        if (r.type != 2 || r.id == 0 || r.id > 0xFFFF)
            continue;
        const anyID id = static_cast<anyID>(r.id);
        const auto it = known.constFind(id);
        if (it == known.cend())
            continue;  // left the server meanwhile (or a query client)
        if (!r.uid.isEmpty() && it->uid != r.uid)
            continue;  // left, and the id belongs to a newcomer now
        if (it->nickname != r.name) {
            out.mismatched << r.name;
            continue;
        }
        ++out.matched;
        if (id != me && !out.ids.contains(id))
            out.ids.append(id);
    }
    return out;
}

bool selectionUntrusted(const SelectionMap& m) { return m.matched == 0 && m.mismatched.size() >= 2; }

QList<SelectedRow> withCurrentNames(QList<SelectedRow> rows, const QHash<uint64, QString>& current)
{
    for (SelectedRow& r : rows)
        if (r.type == 2 && current.contains(r.id))
            r.name = current.value(r.id);
    return rows;
}

}  // namespace doa
