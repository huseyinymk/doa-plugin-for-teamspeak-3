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
#include "logic/protection/configs.h"

#include "logic/i18n.h"
#include "logic/json_fields.h"

#include <QJsonArray>
#include <algorithm>

namespace doa {
namespace {
bool b(const QJsonObject& o, const char* k, bool d) { return o.value(QLatin1String(k)).toBool(d); }
int i(const QJsonObject& o, const char* k, int d) { return o.value(QLatin1String(k)).toInt(d); }
QString s(const QJsonObject& o, const char* k, const QString& d) { return o.value(QLatin1String(k)).toString(d); }
}  // namespace

QJsonObject NotifyAction::toJson() const
{
    return {{QStringLiteral("enabled"), enabled}, {QStringLiteral("kind"), kind == Poke ? QStringLiteral("poke") : QStringLiteral("message")}, {QStringLiteral("text"), text}};
}

NotifyAction NotifyAction::fromJson(const QJsonObject& o, const NotifyAction& d)
{
    NotifyAction a = d;
    a.enabled = b(o, "enabled", d.enabled);
    if (o.contains(QStringLiteral("kind")))
        a.kind = o.value(QStringLiteral("kind")).toString() == QLatin1String("poke") ? Poke : Message;
    a.text = s(o, "text", d.text);
    return a;
}

QJsonObject AntiMoveConfig::toJson() const
{
    return {{QStringLiteral("enabled"), enabled},
            {QStringLiteral("scope"), scope.toJson()},
            {QStringLiteral("exemptTrusted"), exemptTrusted},
            {QStringLiteral("returnOnChannelKick"), returnOnChannelKick},
            {QStringLiteral("notifyMover"), notifyMover.toJson()}};
}

AntiMoveConfig AntiMoveConfig::fromJson(const QJsonObject& o)
{
    AntiMoveConfig c;
    c.enabled = b(o, "enabled", c.enabled);
    c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    c.exemptTrusted = b(o, "exemptTrusted", c.exemptTrusted);
    c.returnOnChannelKick = b(o, "returnOnChannelKick", c.returnOnChannelKick);
    c.notifyMover = NotifyAction::fromJson(o.value(QStringLiteral("notifyMover")).toObject(), c.notifyMover);
    return c;
}

QString guardActionName(GuardAction a) { return i18n(guardActionLabel(a)); }

QString guardActionLabel(GuardAction a)
{
    switch (a) {
        case GuardAction::MoveBack: return I18N_NOOP("Move back to previous channel");
        case GuardAction::MoveDefault: return I18N_NOOP("Move to default channel");
        case GuardAction::MoveTo: return I18N_NOOP("Move to chosen channel");
        case GuardAction::KickChannel: return I18N_NOOP("Kick from channel");
        case GuardAction::MuteLocal: return I18N_NOOP("Mute locally");
        case GuardAction::WarnOnly: return I18N_NOOP("Warn only");
    }
    return {};
}

QString guardActionKey(GuardAction a)
{
    switch (a) {
        case GuardAction::MoveBack: return QStringLiteral("moveBack");
        case GuardAction::MoveDefault: return QStringLiteral("moveDefault");
        case GuardAction::MoveTo: return QStringLiteral("moveTo");
        case GuardAction::KickChannel: return QStringLiteral("kickChannel");
        case GuardAction::MuteLocal: return QStringLiteral("muteLocal");
        case GuardAction::WarnOnly: return QStringLiteral("warnOnly");
    }
    return {};
}

std::optional<GuardAction> guardActionFromName(const QString& name)
{
    // the stable key; older settings have the UI label, which is still read (and saved as the key next time)
    for (GuardAction a : {GuardAction::MoveBack, GuardAction::MoveDefault, GuardAction::MoveTo, GuardAction::KickChannel, GuardAction::MuteLocal, GuardAction::WarnOnly})
        if (guardActionKey(a) == name || guardActionLabel(a) == name)
            return a;
    return std::nullopt;
}

QJsonObject GuardRule::toJson() const
{
    return {{QStringLiteral("enabled"), enabled},
            {QStringLiteral("action"), action == GuardAction::WarnOnly && !unknownAction.isEmpty() ? unknownAction : guardActionKey(action)},
            {QStringLiteral("targetChannel"), static_cast<double>(targetChannel)},
            {QStringLiteral("kickReason"), kickReason},
            {QStringLiteral("message"), message.toJson()},
            {QStringLiteral("escalate"), escalate},
            {QStringLiteral("escalateCount"), escalateCount},
            {QStringLiteral("escalateMinutes"), escalateMinutes},
            {QStringLiteral("escalateReason"), escalateReason},
            {QStringLiteral("exemptTrusted"), exemptTrusted}};
}

GuardRule GuardRule::fromJson(const QJsonObject& o)
{
    GuardRule r;
    r.enabled = b(o, "enabled", r.enabled);
    if (o.contains(QStringLiteral("action"))) {
        const QString stored = o.value(QStringLiteral("action")).toString();
        const std::optional<GuardAction> known = guardActionFromName(stored);
        r.action = known.value_or(GuardAction::WarnOnly);
        if (!known)
            r.unknownAction = stored;
    }
    r.targetChannel = jsonId(o.value(QStringLiteral("targetChannel")));
    r.kickReason = s(o, "kickReason", r.kickReason);
    r.message = NotifyAction::fromJson(o.value(QStringLiteral("message")).toObject(), r.message);
    r.escalate = b(o, "escalate", r.escalate);
    r.escalateCount = std::clamp(i(o, "escalateCount", r.escalateCount), 1, 50);  // the settings page's ranges
    r.escalateMinutes = std::clamp(i(o, "escalateMinutes", r.escalateMinutes), 1, 1440);
    r.escalateReason = s(o, "escalateReason", r.escalateReason);
    r.exemptTrusted = b(o, "exemptTrusted", r.exemptTrusted);
    return r;
}

QJsonObject StayAwayConfig::toJson() const
{
    return {{QStringLiteral("enabled"), enabled}, {QStringLiteral("scope"), scope.toJson()}, {QStringLiteral("rule"), rule.toJson()}};
}

StayAwayConfig StayAwayConfig::fromJson(const QJsonObject& o)
{
    StayAwayConfig c;
    c.enabled = b(o, "enabled", c.enabled);
    c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    if (o.contains(QStringLiteral("rule")))
        c.rule = GuardRule::fromJson(o.value(QStringLiteral("rule")).toObject());
    return c;
}

QJsonObject SpamTypeRules::toJson() const
{
    return {{QStringLiteral("blockAll"), blockAll},
            {QStringLiteral("blockEmpty"), blockEmpty},
            {QStringLiteral("blockLong"), blockLong},
            {QStringLiteral("maxLength"), maxLength},
            {QStringLiteral("blockDuplicates"), blockDuplicates},
            {QStringLiteral("duplicateSeconds"), duplicateSeconds},
            {QStringLiteral("blockFlood"), blockFlood},
            {QStringLiteral("floodCount"), floodCount},
            {QStringLiteral("floodSeconds"), floodSeconds},
            {QStringLiteral("blockedWords"), QJsonArray::fromStringList(blockedWords)}};
}

SpamTypeRules SpamTypeRules::fromJson(const QJsonObject& o)
{
    SpamTypeRules r;
    r.blockAll = b(o, "blockAll", r.blockAll);
    r.blockEmpty = b(o, "blockEmpty", r.blockEmpty);
    r.blockLong = b(o, "blockLong", r.blockLong);
    r.maxLength = std::clamp(i(o, "maxLength", r.maxLength), 1, 8192);  // the settings page's ranges
    r.blockDuplicates = b(o, "blockDuplicates", r.blockDuplicates);
    r.duplicateSeconds = std::clamp(i(o, "duplicateSeconds", r.duplicateSeconds), 1, 3600);
    r.blockFlood = b(o, "blockFlood", r.blockFlood);
    r.floodCount = std::clamp(i(o, "floodCount", r.floodCount), 1, 100);  // 0 would make every message "flood"
    r.floodSeconds = std::clamp(i(o, "floodSeconds", r.floodSeconds), 1, 3600);
    for (const auto v : o.value(QStringLiteral("blockedWords")).toArray())
        r.blockedWords << v.toString();
    return r;
}

QJsonObject SpamConfig::toJson() const
{
    return {{QStringLiteral("enabled"), enabled},
            {QStringLiteral("scope"), scope.toJson()},
            {QStringLiteral("exemptTrusted"), exemptTrusted},
            {QStringLiteral("pokes"), pokes.toJson()},
            {QStringLiteral("privateMsgs"), privateMsgs.toJson()},
            {QStringLiteral("channelMsgs"), channelMsgs.toJson()},
            {QStringLiteral("serverMsgs"), serverMsgs.toJson()},
            {QStringLiteral("noteInChat"), noteInChat},
            {QStringLiteral("noteIncludesText"), noteIncludesText},
            {QStringLiteral("autoReply"), autoReply.toJson()}};
}

SpamConfig SpamConfig::fromJson(const QJsonObject& o)
{
    SpamConfig c;
    c.enabled = b(o, "enabled", c.enabled);
    c.scope = ServerScope::fromJson(o.value(QStringLiteral("scope")).toObject());
    c.exemptTrusted = b(o, "exemptTrusted", c.exemptTrusted);
    c.pokes = SpamTypeRules::fromJson(o.value(QStringLiteral("pokes")).toObject());
    c.privateMsgs = SpamTypeRules::fromJson(o.value(QStringLiteral("privateMsgs")).toObject());
    c.channelMsgs = SpamTypeRules::fromJson(o.value(QStringLiteral("channelMsgs")).toObject());
    c.serverMsgs = SpamTypeRules::fromJson(o.value(QStringLiteral("serverMsgs")).toObject());
    c.noteInChat = b(o, "noteInChat", c.noteInChat);
    c.noteIncludesText = b(o, "noteIncludesText", c.noteIncludesText);
    c.autoReply = NotifyAction::fromJson(o.value(QStringLiteral("autoReply")).toObject(), c.autoReply);
    return c;
}

QJsonObject NotifierRule::toJson() const
{
    return {{QStringLiteral("enabled"), enabled},
            {QStringLiteral("chat"), chat},
            {QStringLiteral("sound"), sound},
            {QStringLiteral("windows"), windows},
            {QStringLiteral("soundFile"), soundFile},
            {QStringLiteral("onLeave"), onLeave},
            {QStringLiteral("skipWhenInChannel"), skipWhenInChannel},
            {QStringLiteral("exemptTrusted"), exemptTrusted},
            {QStringLiteral("messageJoiner"), messageJoiner.toJson()}};
}

NotifierRule NotifierRule::fromJson(const QJsonObject& o)
{
    NotifierRule r;
    r.enabled = b(o, "enabled", r.enabled);
    r.chat = b(o, "chat", r.chat);
    r.sound = b(o, "sound", r.sound);
    r.windows = b(o, "windows", r.windows);
    r.soundFile = o.value(QStringLiteral("soundFile")).toString();
    r.onLeave = b(o, "onLeave", r.onLeave);
    r.skipWhenInChannel = b(o, "skipWhenInChannel", r.skipWhenInChannel);
    r.exemptTrusted = b(o, "exemptTrusted", r.exemptTrusted);
    r.messageJoiner = NotifyAction::fromJson(o.value(QStringLiteral("messageJoiner")).toObject(), r.messageJoiner);
    return r;
}

}  // namespace doa

namespace doa {

QJsonObject keepUnknownKeys(const QJsonObject& stored, const QJsonObject& updated)
{
    QJsonObject out = stored;
    for (auto it = updated.begin(); it != updated.end(); ++it) {
        const QJsonValue old = stored.value(it.key());
        if (it.value().isObject() && old.isObject())
            out.insert(it.key(), keepUnknownKeys(old.toObject(), it.value().toObject()));
        else
            out.insert(it.key(), it.value());
    }
    return out;
}

}  // namespace doa
