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

#include "logic/protection/scope.h"
#include "teamspeak/public_definitions.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <optional>

namespace doa {

// "Send a poke / private message with this text" (placeholders: {nickname} {mover} {channel} {me}).
struct NotifyAction {
    bool enabled = false;
    enum Kind { Poke, Message } kind = Message;
    QString text;
    QJsonObject toJson() const;
    static NotifyAction fromJson(const QJsonObject& o, const NotifyAction& defaults);
};

struct AntiMoveConfig {
    bool enabled = false;
    ServerScope scope;
    bool exemptTrusted = true;
    bool returnOnChannelKick = false;
    NotifyAction notifyMover{false, NotifyAction::Poke, QStringLiteral("Please do not move me.")};
    QJsonObject toJson() const;
    static AntiMoveConfig fromJson(const QJsonObject& o);
};

enum class GuardAction { MoveBack, MoveDefault, MoveTo, KickChannel, MuteLocal, WarnOnly };
// Settings written by this version over settings stored by another one: keys of `updated` win, keys only in `stored`
// (written by a newer version) are kept, nested objects are merged the same way, arrays are replaced.
QJsonObject keepUnknownKeys(const QJsonObject& stored, const QJsonObject& updated);

QString guardActionName(GuardAction a);  // UI label, in the chosen language
QString guardActionLabel(GuardAction a); // the English one (logs, settings of older versions)
QString guardActionKey(GuardAction a);   // JSON value (stable)
// A JSON value: the key, or the label older versions stored. nullopt: a newer version's action.
std::optional<GuardAction> guardActionFromName(const QString& name);

struct GuardRule {
    bool enabled = false;
    GuardAction action = GuardAction::MoveBack;
    uint64 targetChannel = 0;
    QString kickReason = QStringLiteral("This channel is private.");
    NotifyAction message{true, NotifyAction::Message, QStringLiteral("{channel} is private, please do not join.")};
    bool escalate = false;
    int escalateCount = 3;
    int escalateMinutes = 5;
    QString escalateReason = QStringLiteral("Repeatedly joined a protected channel.");
    bool exemptTrusted = true;
    // The stored action when this version does not know it (a newer one's). `action` is WarnOnly then: the mildest one,
    // never an aggressive guess. It is written back as it was, unless another action was chosen.
    QString unknownAction;
    QJsonObject toJson() const;
    static GuardRule fromJson(const QJsonObject& o);
};

struct StayAwayConfig {
    bool enabled = false;
    ServerScope scope;
    GuardRule rule;  // rule.enabled is ignored; `enabled` switches Stay Away
    QJsonObject toJson() const;
    static StayAwayConfig fromJson(const QJsonObject& o);
};

struct SpamTypeRules {
    bool blockAll = false, blockEmpty = true, blockLong = false;
    int maxLength = 300;
    bool blockDuplicates = true;
    int duplicateSeconds = 30;
    bool blockFlood = true;
    int floodCount = 5;
    int floodSeconds = 10;
    QStringList blockedWords;
    QJsonObject toJson() const;
    static SpamTypeRules fromJson(const QJsonObject& o);
};

struct SpamConfig {
    bool enabled = false;
    ServerScope scope;
    bool exemptTrusted = true;
    SpamTypeRules pokes, privateMsgs, channelMsgs, serverMsgs;
    bool noteInChat = true;
    bool noteIncludesText = false;  // the chat note also shows the blocked text
    NotifyAction autoReply{false, NotifyAction::Message, QStringLiteral("Your message was blocked by my spam filter.")};
    QJsonObject toJson() const;
    static SpamConfig fromJson(const QJsonObject& o);
};

struct NotifierRule {
    bool enabled = true;
    bool chat = true, sound = true, windows = false;
    QString soundFile;  // empty = TeamSpeak default sound
    bool onLeave = false;
    bool skipWhenInChannel = false;
    bool exemptTrusted = false;
    NotifyAction messageJoiner{false, NotifyAction::Message, QStringLiteral("Welcome to {channel}, {nickname}!")};
    QJsonObject toJson() const;
    static NotifierRule fromJson(const QJsonObject& o);
};

}  // namespace doa
