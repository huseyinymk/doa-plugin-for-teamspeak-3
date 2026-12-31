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
#include "logic/away/auto_reply.h"

namespace doa {

QJsonObject AutoReplyConfig::toJson() const
{
    return {{QStringLiteral("enabled"), enabled},           {QStringLiteral("privateMsgs"), privateMsgs}, {QStringLiteral("pokes"), pokes},
            {QStringLiteral("onlyWhileAway"), onlyWhileAway}, {QStringLiteral("awayText"), awayText},     {QStringLiteral("normalText"), normalText},
            {QStringLiteral("oncePerAway"), oncePerAway},   {QStringLiteral("exemptTrusted"), exemptTrusted}};
}

AutoReplyConfig AutoReplyConfig::fromJson(const QJsonObject& o)
{
    AutoReplyConfig c;
    c.enabled = o.value(QStringLiteral("enabled")).toBool(c.enabled);
    c.privateMsgs = o.value(QStringLiteral("privateMsgs")).toBool(c.privateMsgs);
    c.pokes = o.value(QStringLiteral("pokes")).toBool(c.pokes);
    c.onlyWhileAway = o.value(QStringLiteral("onlyWhileAway")).toBool(c.onlyWhileAway);
    c.awayText = o.value(QStringLiteral("awayText")).toString(c.awayText);
    c.normalText = o.value(QStringLiteral("normalText")).toString(c.normalText);
    c.oncePerAway = o.value(QStringLiteral("oncePerAway")).toBool(c.oncePerAway);
    c.exemptTrusted = o.value(QStringLiteral("exemptTrusted")).toBool(c.exemptTrusted);
    return c;
}

QString autoReplyText(const AutoReplyConfig& c, bool away, const AutoReplyInput& in)
{
    if (!c.enabled || in.fromMyself || in.fromQuery || in.blocked || (c.exemptTrusted && in.trusted))
        return QString();
    if (in.poke ? !c.pokes : !c.privateMsgs)
        return QString();
    if (away)
        return c.awayText.trimmed().isEmpty() ? QString() : c.awayText;
    return c.onlyWhileAway || c.normalText.trimmed().isEmpty() ? QString() : c.normalText;
}

bool AutoReplyGate::allow(const QString& uid, qint64 nowMs, bool oncePerAway)
{
    if (oncePerAway && repliedWhileAway_.contains(uid))
        return false;
    const auto it = last_.constFind(uid);
    if (it != last_.cend() && nowMs >= *it && nowMs - *it < 30000)  // earlier than the last reply: the clock went back
        return false;
    for (auto old = last_.begin(); old != last_.end();)  // who was answered longer ago needs no entry
        old = nowMs - old.value() >= 30000 ? last_.erase(old) : std::next(old);
    last_.insert(uid, nowMs);
    if (oncePerAway)
        repliedWhileAway_.insert(uid);
    return true;
}

bool AwayPeriods::update(quint64 tab, bool away, const Start& now)
{
    const bool before = anywhere();
    if (!away)
        away_.remove(tab);
    else if (!away_.contains(tab))
        away_.insert(tab, now);
    return !before && anywhere();
}

std::optional<AwayPeriods::Start> AwayPeriods::since(quint64 tab) const
{
    const auto it = away_.constFind(tab);
    return it == away_.cend() ? std::nullopt : std::optional<Start>(it.value());
}

void AwayPeriods::forget(quint64 tab) { away_.remove(tab); }

}  // namespace doa
