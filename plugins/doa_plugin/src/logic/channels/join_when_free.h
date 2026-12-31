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

#include <QHash>
#include <QList>
#include <QSet>

namespace doa {

// What Join When Free knows about the target channel now.
struct JoinTarget {
    bool unlimited = true;
    int maxClients = -1, clients = 0;
    bool familyUnlimited = true;  // an inherited family limit counts as unlimited here
    int maxFamily = -1, familyClients = 0;
    bool password = false, passwordKnown = false;
    bool joinPowerDenied = false;  // the server refused a join for missing join power
};

enum class JoinStep { JoinNow, WaitForSpace, AskPassword, WaitPasswordRemoved, WarnJoinPower, WaitJoinPower };

// The next step: a password first (ask, or wait until it is removed), then the join power (warn and stop, or keep
// trying), then space (wait until a place is free).
JoinStep joinWhenFree(const JoinTarget& t, bool waitPasswordRemoved, bool keepTryingPower);

// After the server said "full" although DOA counted a free place (invisible clients, an inherited family limit):
// the next try waits 5 s, then twice as long each time, at most 2 minutes. Someone leaving resets it.
long long nextJoinBackoffMs(long long currentMs);

// The channel subscriptions of one wait: DOA subscribes to the channels it has to count and gives back only what is
// still its own. A channel the user unsubscribed meanwhile is left alone, and so is everything when they subscribed to
// all channels (TeamSpeak's own switch, or Friend Notifier's option). The maps hold every channel -> subscribed.
class WaitSubscriptions {
  public:
    // The channels to subscribe to now (`wanted`: those to count), remembered as DOA's.
    QList<quint64> request(const QSet<quint64>& wanted, const QHash<quint64, bool>& all);
    // DOA's subscriptions that are not `wanted` any more, to be given back; forgotten here.
    QList<quint64> giveBack(const QSet<quint64>& wanted, const QHash<quint64, bool>& all);
    // The user starts another wait: what they unsubscribed during the last one may be needed again.
    void restart() { handsOff_.clear(); }

  private:
    QSet<quint64> ours_;       // subscribed by DOA
    QSet<quint64> seen_;       // … and seen subscribed since (TeamSpeak takes a moment)
    QSet<quint64> handsOff_;   // unsubscribed by the user meanwhile
    QSet<quint64> elsewhere_;  // not subscribed when the wait started, and not DOA's to subscribe
    bool started_ = false;
};

// A channel and all its sub-channels, from one map channel -> parent (0 = top level).
QSet<quint64> channelFamily(quint64 root, const QHash<quint64, quint64>& parentOf);

}  // namespace doa
