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
#include "logic/channels/join_when_free.h"

namespace doa {

JoinStep joinWhenFree(const JoinTarget& t, bool waitPasswordRemoved, bool keepTryingPower)
{
    if (t.password && !t.passwordKnown)
        return waitPasswordRemoved ? JoinStep::WaitPasswordRemoved : JoinStep::AskPassword;
    if (t.joinPowerDenied)
        return keepTryingPower ? JoinStep::WaitJoinPower : JoinStep::WarnJoinPower;
    const bool full = (!t.unlimited && t.maxClients >= 0 && t.clients >= t.maxClients) ||
                      (!t.familyUnlimited && t.maxFamily >= 0 && t.familyClients >= t.maxFamily);
    return full ? JoinStep::WaitForSpace : JoinStep::JoinNow;
}

long long nextJoinBackoffMs(long long currentMs)
{
    const long long next = currentMs <= 0 ? 5000 : currentMs * 2;
    return next > 120000 ? 120000 : next;
}

QList<quint64> WaitSubscriptions::request(const QSet<quint64>& wanted, const QHash<quint64, bool>& all)
{
    if (!started_) {
        started_ = true;
        for (auto it = all.cbegin(); it != all.cend(); ++it)
            if (!it.value() && !wanted.contains(it.key()))
                elsewhere_.insert(it.key());
    }
    for (const quint64 c : QSet<quint64>(ours_)) {
        if (all.value(c)) {
            seen_.insert(c);
        } else if (seen_.contains(c) && all.contains(c)) {  // was subscribed, is not any more: the user's choice
            ours_.remove(c);
            seen_.remove(c);
            handsOff_.insert(c);
        }
    }
    QList<quint64> now;
    for (const quint64 c : wanted)
        if (all.contains(c) && !all.value(c) && !ours_.contains(c) && !handsOff_.contains(c))
            now.append(c);
    for (const quint64 c : std::as_const(now)) {
        ours_.insert(c);
        elsewhere_.remove(c);
    }
    return now;
}

QList<quint64> WaitSubscriptions::giveBack(const QSet<quint64>& wanted, const QHash<quint64, bool>& all)
{
    // every channel that was not subscribed when the wait started is now: somebody subscribed to all of them
    bool subscribedToAll = false;
    for (const quint64 c : std::as_const(elsewhere_))
        if (all.contains(c)) {
            subscribedToAll = all.value(c);
            if (!subscribedToAll)
                break;
        }
    QList<quint64> back;
    for (const quint64 c : QSet<quint64>(ours_)) {
        if (wanted.contains(c))
            continue;
        ours_.remove(c);
        seen_.remove(c);
        if (!subscribedToAll && all.contains(c))  // a deleted channel needs nothing
            back.append(c);
    }
    return back;
}

QSet<quint64> channelFamily(quint64 root, const QHash<quint64, quint64>& parentOf)
{
    QMultiHash<quint64, quint64> children;
    for (auto it = parentOf.cbegin(); it != parentOf.cend(); ++it)
        children.insert(it.value(), it.key());
    QSet<quint64> family{root};
    QList<quint64> todo{root};
    while (!todo.isEmpty())
        for (quint64 child : children.values(todo.takeLast()))
            if (!family.contains(child)) {
                family.insert(child);
                todo.append(child);
            }
    return family;
}

}  // namespace doa
