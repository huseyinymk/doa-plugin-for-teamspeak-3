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
#include "logic/backup/recreate_order.h"

#include <QStringList>

#include <algorithm>

namespace doa {

uint64 currentId(uint64 id, const RecreateContext& c)
{
    for (int guard = 0; id && guard < 64; ++guard) {
        if (c.existing.contains(id))
            return id;
        if (!c.newIds.contains(id))
            return 0;
        id = c.newIds.value(id);
    }
    return 0;
}

QList<uint64> recreationOrder(const QList<ChannelSnapshot>& toCreate, const QSet<uint64>& existing, const QHash<uint64, Placement>& known)
{
    QHash<uint64, const ChannelSnapshot*> byId;
    for (const ChannelSnapshot& s : toCreate)
        if (!existing.contains(s.id))
            byId.insert(s.id, &s);
    // the sibling to create before `s`: its predecessor, or (gone and not recreated now) that one's own predecessor…
    const auto predecessor = [&](const ChannelSnapshot* s) -> uint64 {
        QSet<uint64> visited{s->id};
        for (uint64 cur = s->order; cur && !visited.contains(cur);) {
            visited.insert(cur);
            if (const ChannelSnapshot* p = byId.value(cur))
                return p->parent == s->parent ? cur : 0;
            if (existing.contains(cur) || !known.contains(cur) || known.value(cur).parent != s->parent)
                return 0;
            cur = known.value(cur).order;
        }
        return 0;
    };
    // Depth first without recursion (thousands of siblings form one chain): a channel's parent and predecessor are
    // written before it. A channel is marked when first reached, so a broken (cyclic) chain still ends.
    struct Frame {
        uint64 id;
        int stage;  // 0: its parent next, 1: its predecessor next, 2: written
    };
    QList<uint64> out;
    QSet<uint64> seen;
    QList<Frame> stack;
    const auto push = [&](uint64 id) {
        if (id && byId.contains(id) && !seen.contains(id)) {
            seen.insert(id);
            stack.append({id, 0});
        }
    };
    for (const ChannelSnapshot& root : toCreate) {
        push(root.id);
        while (!stack.isEmpty()) {
            const int top = static_cast<int>(stack.size()) - 1;
            const ChannelSnapshot* s = byId.value(stack.at(top).id);
            const int stage = stack[top].stage++;
            if (stage == 0) {
                push(s->parent);
            } else if (stage == 1) {
                push(predecessor(s));
            } else {
                out.append(s->id);
                stack.removeLast();
            }
        }
    }
    return out;
}

uint64 orderAfter(const ChannelSnapshot& s, const RecreateContext& c)
{
    QSet<uint64> visited{s.id};
    for (uint64 cur = s.order; cur && !visited.contains(cur);) {
        visited.insert(cur);
        if (const uint64 now = currentId(cur, c))
            return now;
        if (!c.known.contains(cur) || c.known.value(cur).parent != s.parent)
            return 0;  // unknown, or it was not a sibling: no better place than the first
        cur = c.known.value(cur).order;
    }
    return 0;
}

uint64 parentFor(const ChannelSnapshot& s, const RecreateContext& c)
{
    if (!s.parent)
        return 0;
    if (const uint64 now = currentId(s.parent, c))
        return now;
    // by name: the stored path is "Parent / Channel" (a name may contain " / " too, so only the channel is cut off)
    const QString tail = QStringLiteral(" / ") + s.name;
    if (!s.path.endsWith(tail) || s.path.size() == tail.size())
        return 0;
    const QString parentPath = s.path.left(s.path.size() - tail.size());
    for (auto it = c.paths.cbegin(); it != c.paths.cend(); ++it)
        if (it.value() == parentPath && c.existing.contains(it.key()))
            return it.key();
    return 0;
}

QHash<uint64, QString> channelPaths(const QHash<uint64, QPair<uint64, QString>>& tree)
{
    QHash<uint64, QString> out;
    for (auto it = tree.cbegin(); it != tree.cend(); ++it) {
        QStringList parts{it.value().second};
        uint64 p = it.value().first;
        for (int guard = 0; p && guard < 64 && tree.contains(p); ++guard) {
            parts.prepend(tree.value(p).second);
            p = tree.value(p).first;
        }
        out.insert(it.key(), parts.join(QStringLiteral(" / ")));
    }
    return out;
}

QList<ChannelPerm> permsToRestore(const ChannelSnapshot& s, unsigned iconPermId)
{
    QList<ChannelPerm> out = s.permsKnown ? s.perms : QList<ChannelPerm>();
    const bool hasIcon = std::any_of(out.cbegin(), out.cend(), [iconPermId](const ChannelPerm& p) { return p.id == iconPermId; });
    if (s.iconId != 0 && iconPermId != 0 && !hasIcon)
        out.append({iconPermId, static_cast<int>(static_cast<quint32>(s.iconId)), false, false});
    return out;
}

void rememberRecreated(QList<QPair<uint64, uint64>>& map, const QHash<uint64, uint64>& oldToNew, int max)
{
    for (auto it = oldToNew.cbegin(); it != oldToNew.cend(); ++it) {
        for (int i = static_cast<int>(map.size()) - 1; i >= 0; --i)
            if (map.at(i).first == it.key())
                map.removeAt(i);
        map.append({it.key(), it.value()});
    }
    while (map.size() > max)
        map.removeFirst();
}

void trimDeleted(QList<ChannelSnapshot>& deleted, int max, const QString& keepBatch)
{
    const auto kept = [&](const ChannelSnapshot& s) { return !keepBatch.isEmpty() && s.batch == keepBatch; };
    qsizetype others = deleted.size() - std::count_if(deleted.cbegin(), deleted.cend(), kept);
    for (int i = 0; others > max && i < deleted.size();) {
        if (kept(deleted.at(i))) {
            ++i;
        } else {
            deleted.removeAt(i);
            --others;
        }
    }
}

ChannelSnapshot forRecreation(ChannelSnapshot s)
{
    if (!s.permanent && !s.semiPermanent)
        s.semiPermanent = true;
    return s;
}

bool createdMatches(const QString& expectedName, uint64 expectedParent, const QString& name, uint64 parent)
{
    return parent == expectedParent && name == expectedName;
}

QList<int> expandSelection(const QList<ChannelSnapshot>& deleted, const QList<int>& selected, const QSet<uint64>& existing)
{
    const auto gap = [&](int a, int b) { return qAbs(deleted.at(a).deletedAt.secsTo(deleted.at(b).deletedAt)); };
    QSet<int> out;
    for (int i : selected)
        if (i >= 0 && i < deleted.size())
            out.insert(i);
    // sub-channels deleted together with a selected row
    QSet<int> family = out;
    for (bool grew = true; grew;) {
        grew = false;
        for (int j = 0; j < deleted.size(); ++j) {
            if (family.contains(j))
                continue;
            for (int k : std::as_const(family))
                if (deleted.at(j).parent == deleted.at(k).id && gap(j, k) <= 10) {
                    family.insert(j);
                    grew = true;
                    break;
                }
        }
    }
    out = family;
    // the parent chain that no longer exists: the deleted entry of that parent closest in time
    for (int i : family) {
        int cur = i;
        while (deleted.at(cur).parent != 0 && !existing.contains(deleted.at(cur).parent)) {
            int best = -1;
            for (int j = 0; j < deleted.size(); ++j)
                if (deleted.at(j).id == deleted.at(cur).parent && (best < 0 || gap(j, cur) < gap(best, cur)))
                    best = j;
            if (best < 0 || out.contains(best))
                break;
            out.insert(best);
            cur = best;
        }
    }
    QList<int> list = out.values();
    std::sort(list.begin(), list.end());
    return list;
}

}  // namespace doa
