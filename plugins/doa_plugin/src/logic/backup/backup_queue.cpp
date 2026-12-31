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
#include "logic/backup/backup_queue.h"

#include "logic/json_fields.h"

namespace doa {

void BackupQueue::enqueue(uint64 channel)
{
    needed_.insert(channel);
    if (waitingSet_.contains(channel) || outstanding_.contains(channel))
        return;
    refreshSet_.remove(channel);
    waiting_.append(channel);
    waitingSet_.insert(channel);
}

void BackupQueue::enqueueFirst(uint64 channel)
{
    needed_.insert(channel);
    if (outstanding_.contains(channel))
        return;
    refreshSet_.remove(channel);
    waiting_.removeAll(channel);
    waiting_.prepend(channel);
    waitingSet_.insert(channel);
}

void BackupQueue::enqueueRefresh(uint64 channel)
{
    if (needed_.contains(channel)) {
        enqueue(channel);  // not answered the last time
        return;
    }
    if (refreshSet_.contains(channel) || outstanding_.contains(channel))
        return;
    refresh_.append(channel);
    refreshSet_.insert(channel);
}

std::optional<uint64> BackupQueue::next(qint64 nowMs)
{
    if (!sentAt_.isEmpty() && sentAt_.last() > nowMs)
        sentAt_.clear();  // sent "in the future": the clock went back
    while (!sentAt_.isEmpty() && sentAt_.first() <= nowMs - 1000)
        sentAt_.removeFirst();
    if (sentAt_.size() >= perSecond_)
        return std::nullopt;
    const auto take = [](QList<uint64>& list, QSet<uint64>& set) -> uint64 {
        while (!list.isEmpty()) {
            const uint64 c = list.takeFirst();
            if (set.remove(c))
                return c;
        }
        return 0;
    };
    uint64 c = take(waiting_, waitingSet_);
    if (!c)
        c = take(refresh_, refreshSet_);
    if (!c)
        return std::nullopt;
    outstanding_.insert(c);
    sentAt_.append(nowMs);
    return c;
}

void BackupQueue::done(uint64 channel)
{
    outstanding_.remove(channel);
    needed_.remove(channel);
}

void BackupQueue::unanswered(uint64 channel) { outstanding_.remove(channel); }

void BackupQueue::askAgain(uint64 channel)
{
    outstanding_.remove(channel);
    enqueueRefresh(channel);  // a needed one goes to the needed ones
}

void BackupQueue::retryNeeded()
{
    const QSet<uint64> needed = needed_;
    for (uint64 c : needed)
        enqueue(c);
}

void BackupQueue::remove(uint64 channel)
{
    outstanding_.remove(channel);
    needed_.remove(channel);
    waitingSet_.remove(channel);
    refreshSet_.remove(channel);
}

bool isPermissionError(unsigned error, unsigned failedPermission)
{
    return failedPermission != 0 || (error & 0xFF00u) == 0x0A00u;  // 0x0Axx: permission errors
}

GateStep deleteAllGate(int pendingBackups, qint64 nowMs, qint64 deadlineMs, bool cancelled)
{
    if (cancelled)
        return GateStep::Cancelled;
    if (pendingBackups <= 0)
        return GateStep::Proceed;
    return nowMs >= deadlineMs ? GateStep::Ask : GateStep::Wait;
}

QJsonObject remapChannelIds(const QJsonObject& rules, const QHash<uint64, uint64>& oldToNew)
{
    // the channel a rule moves clients to ("Move to chosen channel") may be a recreated one too
    const auto withTarget = [&oldToNew](const QJsonValue& v) -> QJsonValue {
        if (!v.isObject())
            return v;
        QJsonObject rule = v.toObject();
        const uint64 target = jsonId(rule.value(QStringLiteral("targetChannel")));
        if (target == 0 || !oldToNew.contains(target))
            return v;
        rule.insert(QStringLiteral("targetChannel"), static_cast<double>(oldToNew.value(target)));
        return rule;
    };
    QJsonObject out;
    for (auto it = rules.begin(); it != rules.end(); ++it) {
        bool ok = false;
        const uint64 id = it.key().toULongLong(&ok);
        if (ok && oldToNew.contains(id))
            continue;  // added under its new id below
        out.insert(it.key(), withTarget(it.value()));
    }
    for (auto it = rules.begin(); it != rules.end(); ++it) {
        bool ok = false;
        const uint64 id = it.key().toULongLong(&ok);
        if (ok && oldToNew.contains(id))
            out.insert(QString::number(oldToNew.value(id)), withTarget(it.value()));
    }
    return out;
}

QJsonArray remapIdArray(const QJsonArray& ids, const QHash<uint64, uint64>& oldToNew)
{
    QJsonArray out;
    for (const QJsonValue& v : ids) {
        const uint64 id = jsonId(v);  // 0 for anything that is not an id (negative, broken): left as it is
        if (id == 0 || !oldToNew.contains(id))
            out.append(v);
        else  // the same JSON type as before: a string id stays a string
            out.append(v.isString() ? QJsonValue(QString::number(oldToNew.value(id))) : QJsonValue(static_cast<double>(oldToNew.value(id))));
    }
    return out;
}

}  // namespace doa
