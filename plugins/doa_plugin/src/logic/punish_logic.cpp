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
#include "logic/punish_logic.h"

#include "logic/i18n.h"
#include "logic/text_cut.h"

#include <QHash>

namespace doa {

QList<uint64> deletableChannels(const QList<ChannelNode>& channels)
{
    QHash<uint64, uint64> parentOf;
    for (const auto& c : channels)
        parentOf.insert(c.id, c.parent);
    QSet<uint64> keep;  // default channel and all its ancestors
    for (const auto& c : channels) {
        if (!c.isDefault)
            continue;
        for (uint64 id = c.id; id != 0 && !keep.contains(id); id = parentOf.value(id, 0))  // a parent loop (broken state) ends
            keep.insert(id);
    }
    QList<uint64> out;
    for (const auto& c : channels)
        if (!keep.contains(c.id) && (c.parent == 0 || keep.contains(c.parent)))
            out.append(c.id);
    return out;
}

QList<uint64> newBanIds(const QSet<uint64>& before, const QList<BanRecord>& after, uint64 myDbId)
{
    QList<uint64> out;
    for (const auto& b : after)
        if (!before.contains(b.id) && b.invokerDbId == myDbId)
            out.append(b.id);
    return out;
}

}  // namespace doa

namespace doa {

QList<uint64> remainingAfterUndo(const QList<uint64>& ids, const QStringList& okLabels)
{
    QList<uint64> out;
    for (uint64 id : ids)
        if (!okLabels.contains(QStringLiteral("ban #%1").arg(id)))
            out.append(id);
    return out;
}

QString namePreview(const QStringList& names, int max)
{
    QStringList shown;
    for (int i = 0; i < names.size() && i < max; ++i) {
        const QString& n = names.at(i);
        shown << (n.size() > 40 ? leftWhole(n, 39) + QChar(0x2026) : n);
    }
    QString text = shown.join(QStringLiteral(", "));
    if (names.size() > max)
        text = i18n("%1 and %2 more").arg(text, QString::number(names.size() - max));
    return text;
}

QString deleteAllText(const QStringList& names)
{
    // at most 15 names: on a big server the full list made the confirmation taller than the screen
    const QString what = names.size() == 1
                             ? i18n("1 channel and all its sub-channels will be deleted permanently. Clients inside are moved to the default channel.")
                             : i18n("%1 channels and all their sub-channels will be deleted permanently. Clients inside are moved to the default channel.")
                                   .arg(names.size());
    return what + QStringLiteral("\n\n") + namePreview(names, 15);
}

QString withCount(const QString& text, int n)
{
    QString out = text;
    if (n == 1)  // (English only: a translation has to fit every number)
        for (const char* word : {"client", "Client", "channel", "Channel"}) {
            const QString one = QStringLiteral("%1 ") + QLatin1String(word);
            out.replace(one + QLatin1Char('s'), one);
        }
    return out.replace(QLatin1String("%1"), QString::number(n));
}

}  // namespace doa
