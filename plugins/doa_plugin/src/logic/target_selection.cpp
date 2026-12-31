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
#include "logic/target_selection.h"

namespace doa {

void TargetSelection::reset(const QList<TargetClient>& clients)
{
    order_.clear();
    clients_.clear();
    checked_.clear();
    left_.clear();
    newTicked_ = true;
    for (const auto& c : clients)
        upsert(c);
}

void TargetSelection::upsert(const TargetClient& c)
{
    const QString known = clients_.value(c.id).uid;
    if (!known.isEmpty() && !c.uid.isEmpty() && known != c.uid)
        remove(c.id);  // the ID was reused: what was chosen for the client who left does not count for this one
    if (!clients_.contains(c.id)) {
        order_.append(c.id);
        checked_.insert(c.id, !c.trusted && left_.value(c.uid, newTicked_));
    } else if (c.trusted && !clients_.value(c.id).trusted) {
        checked_[c.id] = false;  // just added to the Trusted List: exclude, like a newcomer
    }
    clients_.insert(c.id, c);
}

void TargetSelection::remove(anyID id)
{
    if (const QString uid = clients_.value(id).uid; !uid.isEmpty())
        left_.insert(uid, isChecked(id));
    order_.removeAll(id);
    clients_.remove(id);
    checked_.remove(id);
}

void TargetSelection::setChecked(anyID id, bool checked)
{
    if (clients_.contains(id))
        checked_[id] = checked;
}

void TargetSelection::setAll(bool checked)
{
    newTicked_ = checked;
    left_.clear();
    for (anyID id : std::as_const(order_))
        checked_[id] = checked && !clients_.value(id).trusted;  // trusted clients are only ever ticked by hand
}

QList<TargetClient> TargetSelection::clients() const
{
    QList<TargetClient> out;
    for (anyID id : order_)
        out.append(clients_.value(id));
    return out;
}

QList<anyID> TargetSelection::checkedIds() const
{
    QList<anyID> out;
    for (anyID id : order_)
        if (checked_.value(id))
            out.append(id);
    return out;
}

int TargetSelection::checkedCount() const { return static_cast<int>(checkedIds().size()); }

}  // namespace doa
