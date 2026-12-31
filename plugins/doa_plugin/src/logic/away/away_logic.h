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

#include "logic/away/mic_arbiter.h"
#include "logic/protection/scope.h"
#include "teamspeak/public_definitions.h"

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QString>

namespace doa {

// Away settings (global "away"). The AFK channel is per server (server file "away.afkChannel").
struct AwayConfig {
    bool autoAway = false;
    int idleMinutes = 10;
    bool onLock = false;  // going away while Windows is locked (works without autoAway; opt-in)
    QString message = QStringLiteral("Away since {time}");
    bool muteMic = true, muteSpeakers = false;
    bool moveToAfk = false, returnToChannel = true;
    ServerScope scope;

    QJsonObject toJson() const;
    static AwayConfig fromJson(const QJsonObject& o);
};

struct AwayInputs {
    int idleSecs = 0;
    bool locked = false;
    bool manual = false;             // "Set Away" in DOA
    bool alreadyAwayByHand = false;  // away in TeamSpeak without DOA
};

// Whether DOA's away should be on now: "Set Away" (until "Back"), idle for idleMinutes (autoAway), or Windows locked
// (onLock). Never while I am already away by hand in TeamSpeak (DOA keeps out of it).
bool shouldBeAway(const AwayConfig& c, const AwayInputs& in);

struct SelfState {
    bool away = false;
    QString awayMessage;
    bool micMuted = false, speakersMuted = false;
    uint64 channel = 0;
};

// What DOA changed when going away (only what was not already so). `mic`: Away holds the microphone arbiter, which
// knows whether the mute is DOA's to undo.
struct AwayChanges {
    bool away = false, mic = false, speakers = false, moved = false;
    uint64 fromChannel = 0, toChannel = 0;  // moved to the AFK channel: from where, to which one
    QString message;    // the away message DOA wrote last (filled by the module)
    QString serverUid;  // the server of the tab when DOA made the changes (a tab can connect to another server)
    bool taken = false;  // last seen: the user took the away status over (awayTaken), so a reconnect does not set DOA's
    bool speakersSeen = false;  // DOA's speaker mute showed in TeamSpeak
};
AwayChanges planAway(const AwayConfig& c, const SelfState& now, uint64 afkChannel);

// The user wrote an away message of their own while DOA's away was on: DOA stops updating it and leaves it (and the
// away status with it) when they come back. Spaces at the ends do not count.
bool awayMessageTaken(const AwayChanges& made, const QString& currentMessage);
// The same, or the user switched the away status off in TeamSpeak.
bool awayTaken(const AwayChanges& made, const SelfState& now);
// My own status changed while DOA's away is on: remembers what the user took over by hand. Speakers they unmuted are not
// DOA's any more, so muting them again by hand is theirs too (the microphone: MicArbiter::sync).
void noteMyDoing(AwayChanges& made, const SelfState& now);

// The tab connected to another server while DOA's away is on: what TeamSpeak kept on the tab from DOA's earlier changes
// (`made`: away status with DOA's message, speaker mute) stays DOA's to undo, although `planned` found it already so.
AwayChanges carryOver(const AwayChanges& made, AwayChanges planned, const SelfState& now);

// Coming back: undo only DOA's own changes that are still in place (the microphone: the arbiter); return to the old
// channel only from the AFK channel (moved elsewhere by hand meanwhile: stay).
struct RestorePlan {
    bool unaway = false, unmuteSpeakers = false;
    uint64 returnTo = 0;
};
RestorePlan restoreFor(const AwayChanges& made, const SelfState& now, uint64 afkChannel, bool returnToChannel);

// Idle seconds for Auto Away: keyboard/mouse idle time, but speaking (voice activation, push-to-talk on a gamepad)
// counts as activity too. Times: monotonic milliseconds (monoMs()); lastTalkMs 0 = never talked, and a talk time
// later than now (a clock that went back) is ignored.
int effectiveIdleSecs(int inputIdleSecs, qint64 lastTalkMs, qint64 nowMs);

// {time} = when I went away (HH:mm, wall clock), {duration} = how long ("1h 05m", "7m") from `awaySecs`, the elapsed
// time on the monotonic clock (a clock change does not alter it). `extra` fills more placeholders (an auto reply's
// {nickname}); everything is filled in one pass (fillPlaceholders), so a filled-in value is never filled again.
QString fillAwayMessage(const QString& tpl, const QDateTime& since, qint64 awaySecs, const QHash<QString, QString>& extra = {});

}  // namespace doa
