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
#include "teamspeak/public_errors.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSet>
#include <optional>

namespace doa {

// Channels waiting for their backup requests (description + permission list). At most `perSecond` channels are
// asked in any 1000 ms, and a channel is never asked again while its previous request is outstanding.
// A channel whose copy misses something (new, changed, not read yet) is "needed" until it was answered; needed channels
// go before the refresh of complete copies, and only they hold up Delete All Channels.
class BackupQueue {
  public:
    explicit BackupQueue(int perSecond = 4) : perSecond_(perSecond) {}

    void enqueue(uint64 channel);                 // needed; not queued twice (waiting or outstanding)
    void enqueueFirst(uint64 channel);            // needed, and the next one to ask
    void enqueueRefresh(uint64 channel);          // asked again when nothing needed waits
    std::optional<uint64> next(qint64 nowMs);     // the next channel to ask now, if the rate allows
    void done(uint64 channel);                    // its answer arrived
    void unanswered(uint64 channel);              // no answer came: a needed channel stays needed (see retryNeeded)
    void askAgain(uint64 channel);                // not processed (flooding): back to where it came from
    void retryNeeded();                           // asks for every needed channel again that is not queued
    void remove(uint64 channel);                  // the channel was deleted
    void slowDown() { perSecond_ = perSecond_ > 1 ? perSecond_ / 2 : 1; }  // the server reported flooding
    int perSecond() const { return perSecond_; }
    bool idle() const { return waitingSet_.isEmpty() && refreshSet_.isEmpty() && outstanding_.isEmpty(); }
    bool isOutstanding(uint64 channel) const { return outstanding_.contains(channel); }
    const QSet<uint64>& needed() const { return needed_; }

  private:
    int perSecond_;
    QList<uint64> waiting_, refresh_;
    QSet<uint64> waitingSet_, refreshSet_;  // what really waits (the lists may hold entries taken out meanwhile)
    QSet<uint64> outstanding_, needed_;
    QList<qint64> sentAt_;
};

// A failed permission-list request that means "not allowed to read channel permissions here" (then the backup stops
// asking for them on that server). Other errors (the channel was deleted meanwhile, flooding) do not.
bool isPermissionError(unsigned error, unsigned failedPermission);

// Delete All Channels waits until every channel is backed up: proceed, keep waiting, the user cancelled, or the wait
// ran out with copies missing (then the user is asked; it never deletes on its own).
enum class GateStep { Proceed, Wait, Cancelled, Ask };
GateStep deleteAllGate(int pendingBackups, qint64 nowMs, qint64 deadlineMs, bool cancelled);

// Channel ids in DOA's own rules after channels were recreated with new ids (old -> new).
// remapChannelIds: object keyed by channel id (antiChannelJoin.rules, notifier.rules); remapIdArray: id arrays
// (antiMove.allowedChannels). Ids not in the map stay as they are.
QJsonObject remapChannelIds(const QJsonObject& rules, const QHash<uint64, uint64>& oldToNew);
QJsonArray remapIdArray(const QJsonArray& ids, const QHash<uint64, uint64>& oldToNew);
// Rules by channel as the settings pages hold them: like remapChannelIds, the keys only.
template <class Rule> QMap<uint64, Rule> remapKeys(const QMap<uint64, Rule>& rules, const QHash<uint64, uint64>& oldToNew)
{
    QMap<uint64, Rule> out;
    for (auto it = rules.cbegin(); it != rules.cend(); ++it)
        if (!oldToNew.contains(it.key()))
            out.insert(it.key(), it.value());
    for (auto it = rules.cbegin(); it != rules.cend(); ++it)
        if (oldToNew.contains(it.key()))
            out.insert(oldToNew.value(it.key()), it.value());
    return out;
}

}  // namespace doa
