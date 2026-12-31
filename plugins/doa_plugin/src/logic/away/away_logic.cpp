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
#include "logic/away/away_logic.h"

#include "logic/protection/placeholders.h"

#include <algorithm>

namespace doa {

QJsonObject AwayConfig::toJson() const
{
    return {{QStringLiteral("autoAway"), autoAway},       {QStringLiteral("idleMinutes"), idleMinutes}, {QStringLiteral("onLock"), onLock},
            {QStringLiteral("message"), message},         {QStringLiteral("muteMic"), muteMic},         {QStringLiteral("muteSpeakers"), muteSpeakers},
            {QStringLiteral("moveToAfk"), moveToAfk},     {QStringLiteral("returnToChannel"), returnToChannel},
            {QStringLiteral("scope"), scope.toJson()}};
}

AwayConfig AwayConfig::fromJson(const QJsonObject& o)
{
    AwayConfig c;
    c.autoAway = o.value(QStringLiteral("autoAway")).toBool(c.autoAway);
    c.idleMinutes = std::clamp(o.value(QStringLiteral("idleMinutes")).toInt(c.idleMinutes), 1, 600);  // the settings page's range
    c.onLock = o.value(QStringLiteral("onLock")).toBool(c.onLock);
    c.message = o.value(QStringLiteral("message")).toString(c.message);
    c.muteMic = o.value(QStringLiteral("muteMic")).toBool(c.muteMic);
    c.muteSpeakers = o.value(QStringLiteral("muteSpeakers")).toBool(c.muteSpeakers);
    c.moveToAfk = o.value(QStringLiteral("moveToAfk")).toBool(c.moveToAfk);
    c.returnToChannel = o.value(QStringLiteral("returnToChannel")).toBool(c.returnToChannel);
    if (o.contains(QStringLiteral("scope")))
        c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    return c;
}

bool shouldBeAway(const AwayConfig& c, const AwayInputs& in)
{
    if (in.manual)
        return true;
    if (in.alreadyAwayByHand)
        return false;
    return (c.autoAway && in.idleSecs >= c.idleMinutes * 60) || (c.onLock && in.locked);
}

AwayChanges planAway(const AwayConfig& c, const SelfState& now, uint64 afkChannel)
{
    AwayChanges m;
    m.away = !now.away;
    m.mic = c.muteMic;  // also when muted by hand: the arbiter then keeps it as the user's (see MicArbiter)
    m.speakers = c.muteSpeakers && !now.speakersMuted;
    m.moved = c.moveToAfk && afkChannel != 0 && now.channel != afkChannel;
    m.fromChannel = now.channel;
    m.toChannel = afkChannel;
    return m;
}

bool awayMessageTaken(const AwayChanges& made, const QString& currentMessage)
{
    return made.away && currentMessage.trimmed() != made.message.trimmed();
}

bool awayTaken(const AwayChanges& made, const SelfState& now)
{
    return made.away && (!now.away || awayMessageTaken(made, now.awayMessage));
}

void noteMyDoing(AwayChanges& made, const SelfState& now)
{
    if (made.away)
        made.taken = awayTaken(made, now);
    if (now.speakersMuted)
        made.speakersSeen = true;
    else if (made.speakersSeen)  // (before that the mute may only not show yet)
        made.speakers = false;
}

AwayChanges carryOver(const AwayChanges& made, AwayChanges planned, const SelfState& now)
{
    planned.away = planned.away || (made.away && !awayTaken(made, now));
    planned.speakers = planned.speakers || (made.speakers && now.speakersMuted);
    return planned;
}

RestorePlan restoreFor(const AwayChanges& made, const SelfState& now, uint64 afkChannel, bool returnToChannel)
{
    RestorePlan r;
    r.unaway = made.away && now.away && !awayMessageTaken(made, now.awayMessage);
    r.unmuteSpeakers = made.speakers && now.speakersMuted;
    // (the AFK channel of now too: it may have been recreated, with a new id)
    if (made.moved && returnToChannel && now.channel != 0 && (now.channel == made.toChannel || now.channel == afkChannel))
        r.returnTo = made.fromChannel;
    return r;
}

int effectiveIdleSecs(int inputIdleSecs, qint64 lastTalkMs, qint64 nowMs)
{
    if (lastTalkMs <= 0 || lastTalkMs > nowMs)  // never talked, or "in the future" (the clock went back): unknown
        return inputIdleSecs;
    return static_cast<int>(qMin<qint64>(inputIdleSecs, (nowMs - lastTalkMs) / 1000));
}

QString fillAwayMessage(const QString& tpl, const QDateTime& since, qint64 awaySecs, const QHash<QString, QString>& extra)
{
    const qint64 mins = qMax<qint64>(0, awaySecs / 60);
    QHash<QString, QString> vars = extra;
    vars.insert(QStringLiteral("time"), since.toString(QStringLiteral("HH:mm")));
    vars.insert(QStringLiteral("duration"),
                mins >= 60 ? QStringLiteral("%1h %2m").arg(mins / 60).arg(mins % 60, 2, 10, QLatin1Char('0')) : QStringLiteral("%1m").arg(mins));
    return fillPlaceholders(tpl, vars);
}

}  // namespace doa
