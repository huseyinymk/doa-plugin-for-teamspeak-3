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
#include "logic/friends/friend_list.h"

#include <QJsonArray>
#include <QSet>

#include <algorithm>

namespace doa {

bool FriendsConfig::isFriend(const QString& uid) const
{
    return std::any_of(friends.cbegin(), friends.cend(), [&](const Friend& f) { return f.uid == uid; });
}

QString FriendsConfig::labelFor(const QString& uid, const QString& nickname) const
{
    for (const Friend& f : friends)
        if (f.uid == uid && !f.label.isEmpty())
            return f.label;
    return nickname;
}

QJsonObject FriendsConfig::toJson() const
{
    QJsonArray list;
    for (const Friend& f : friends)
        list.append(QJsonObject{{QStringLiteral("uid"), f.uid.trimmed()}, {QStringLiteral("label"), f.label.trimmed()}});
    return {{QStringLiteral("list"), list},           {QStringLiteral("chatLine"), chatLine},       {QStringLiteral("sound"), sound},
            {QStringLiteral("tray"), tray},           {QStringLiteral("notifyLeave"), notifyLeave}, {QStringLiteral("subscribeAll"), subscribeAll}};
}

FriendsConfig FriendsConfig::fromJson(const QJsonObject& o)
{
    FriendsConfig c;
    QSet<QString> seen;
    for (const QJsonValue& v : o.value(QStringLiteral("list")).toArray()) {
        const QJsonObject f = v.toObject();
        const QString uid = f.value(QStringLiteral("uid")).toString().trimmed();
        if (uid.isEmpty() || seen.contains(uid))
            continue;
        seen.insert(uid);
        c.friends.append({uid, f.value(QStringLiteral("label")).toString().trimmed()});
    }
    c.chatLine = o.value(QStringLiteral("chatLine")).toBool(true);
    c.sound = o.value(QStringLiteral("sound")).toBool(true);
    c.tray = o.value(QStringLiteral("tray")).toBool(true);
    c.notifyLeave = o.value(QStringLiteral("notifyLeave")).toBool(false);
    c.subscribeAll = o.value(QStringLiteral("subscribeAll")).toBool(false);
    return c;
}

bool shouldNotify(const QString& key, qint64 nowMs, QHash<QString, qint64>& lastNotified)
{
    const auto it = lastNotified.constFind(key);
    if (it != lastNotified.cend() && nowMs >= *it && nowMs - *it < 60000)  // earlier than the last one: the clock went back
        return false;
    // drop notes older than the window, so the map does not grow over a long session
    for (auto old = lastNotified.begin(); old != lastNotified.end();)
        old = nowMs - old.value() >= 60000 ? lastNotified.erase(old) : std::next(old);
    lastNotified.insert(key, nowMs);
    return true;
}

QString friendNotifyKey(const QString& serverUid, const QString& uid, bool joined)
{
    return serverUid + QLatin1Char('|') + uid + (joined ? QLatin1Char('+') : QLatin1Char('-'));
}

Sighting sightingOf(uint64 oldChannel, uint64 newChannel, int visibility, bool bySubscription)
{
    if (newChannel == 0)
        return bySubscription ? Sighting::OutOfView : Sighting::Left;
    if (oldChannel == 0)
        return bySubscription ? Sighting::CameInView : Sighting::Joined;
    if (visibility == ENTER_VISIBILITY)
        return Sighting::CameInView;
    return visibility == LEAVE_VISIBILITY ? Sighting::OutOfView : Sighting::None;
}

void FriendPresence::appeared(uint64 tab, anyID client, const QString& uid, const QString& nickname, bool isFriend)
{
    const QPair<uint64, anyID> key{tab, client};
    present_.remove(key);
    if (isFriend)
        present_.insert(key, {uid, nickname});
}

std::optional<FriendPresence::Who> FriendPresence::left(uint64 tab, anyID client)
{
    const auto it = present_.find({tab, client});
    if (it == present_.end())
        return std::nullopt;
    const Who who = it.value();
    present_.erase(it);
    return who;
}

void FriendPresence::forget(uint64 tab, anyID client) { present_.remove({tab, client}); }

void FriendPresence::forgetUid(const QString& uid)
{
    for (auto it = present_.begin(); it != present_.end();)
        it = it->uid == uid ? present_.erase(it) : std::next(it);
}

void FriendPresence::clearTab(uint64 tab)
{
    for (auto it = present_.begin(); it != present_.end();)
        it = it.key().first == tab ? present_.erase(it) : std::next(it);
}

}  // namespace doa
