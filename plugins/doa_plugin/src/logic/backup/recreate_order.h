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

#include "logic/backup/channel_snapshot.h"

#include <QHash>
#include <QList>
#include <QSet>

namespace doa {

// Where a channel was in the tree (from the backup copy or a deleted entry): its parent and the sibling it was shown below.
struct Placement {
    uint64 parent = 0, order = 0;
};

// What is known while deleted channels are created again.
struct RecreateContext {
    QSet<uint64> existing;             // channel ids that exist now
    QHash<uint64, uint64> newIds;      // old id -> the id it was recreated with (this run and earlier ones)
    QHash<uint64, Placement> known;    // old ids of channels that are gone: where they were
    QHash<uint64, QString> paths;      // existing channel id -> "Parent / Channel"
};

// The id a channel has now: itself if it exists, else the id it was recreated with (also when that one was recreated
// again later); 0 = gone.
uint64 currentId(uint64 id, const RecreateContext& c);

// Creation order for deleted channels: a parent before its children, and a channel after the sibling it was shown
// below when that sibling is recreated too. A sibling that is gone and not recreated is skipped: its own predecessor
// counts (`known`). Otherwise the given order is kept. Iterative: any depth or chain length.
QList<uint64> recreationOrder(const QList<ChannelSnapshot>& toCreate, const QSet<uint64>& existing,
                              const QHash<uint64, Placement>& known = {});

// The channel to place `s` below, as it exists now: its stored predecessor, else (that one is gone) the predecessor's
// own predecessor and so on, while they were siblings of `s`; 0 = first.
uint64 orderAfter(const ChannelSnapshot& s, const RecreateContext& c);

// The parent to create `s` under: the old parent if it still exists, else the channel it was recreated as, else the
// existing channel at the parent's stored path ("Parent / Channel" minus the channel); 0 = the top level.
uint64 parentFor(const ChannelSnapshot& s, const RecreateContext& c);

// "A / B / C" for every channel of a tree given as id -> (parent, name).
QHash<uint64, QString> channelPaths(const QHash<uint64, QPair<uint64, QString>>& tree);

// Rows of the "deleted" list to recreate for a selection (indexes into `deleted`, ascending): the selected rows, their
// deleted parent chain (parents that do not exist any more), and the sub-channels deleted with them (within 10 s).
QList<int> expandSelection(const QList<ChannelSnapshot>& deleted, const QList<int>& selected, const QSet<uint64>& existing);

// Keeps the deleted list at `max` entries by dropping the oldest, but never an entry of `keepBatch` (the last Delete All
// Channels run must stay restorable as a whole, even when it alone is larger than `max`).
void trimDeleted(QList<ChannelSnapshot>& deleted, int max, const QString& keepBatch);

// The settings a deleted channel is created with: a temporary channel becomes semi-permanent (TeamSpeak would move me
// into it and delete it again as soon as it is empty).
ChannelSnapshot forRecreation(ChannelSnapshot s);

// A channel announced as created by me is the one being recreated only if its name and parent match.
bool createdMatches(const QString& expectedName, uint64 expectedParent, const QString& name, uint64 parent);

// The permissions to set on a recreated channel: the saved ones (when they could be read), and its icon (permission
// i_icon_id = `iconPermId`, 0 = not known) when that is not among them.
QList<ChannelPerm> permsToRestore(const ChannelSnapshot& s, unsigned iconPermId);

// The old -> new id map kept between runs: newest last, at most `max` pairs (an old id appears once).
void rememberRecreated(QList<QPair<uint64, uint64>>& map, const QHash<uint64, uint64>& oldToNew, int max);

}  // namespace doa
