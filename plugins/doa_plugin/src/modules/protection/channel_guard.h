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

#include "core/module.h"
#include "core/server_state.h"
#include "logic/protection/anti_move_brake.h"
#include "logic/protection/configs.h"
#include "logic/protection/rate_limiter.h"

#include <QHash>
#include <QList>
#include <functional>

namespace doa {

// Shared engine of Stay Away and Anti Channel Join: applies a GuardRule to a client that entered a guarded channel.
// Moves, kicks and messages go through the AutoSender (paced, flood-safe) on behalf of `owner`.
class ChannelGuard {
  public:
    ChannelGuard(Module* owner, QString label) : owner_(owner), label_(std::move(label)) {}
    ~ChannelGuard();

    // True for events where a client (not me) entered ev.newChannel on their own or was moved there by someone else.
    static bool isEntering(const ClientMoveEvent& ev);

    // Applies `rule` to ev.clientId, who entered ev.newChannel. `enforcing`: this tab is the one of my tabs that moves,
    // kicks, messages and escalates; the others only mute locally (a local mute belongs to each connection).
    // Returns true if an action was taken.
    bool handleJoin(const ClientMoveEvent& ev, const GuardRule& rule, bool enforcing = true);

    // Call for every move event: unmutes clients we muted once they leave their guarded channel.
    void trackMove(const ClientMoveEvent& ev);
    // Call for every client update: a client I unmuted by hand is not ours any more, and one whose groups are trusted
    // now is unmuted (`ruleNow` as below).
    void clientUpdated(uint64 sch, anyID client, const std::function<GuardRule(uint64 sch, uint64 channel)>& ruleNow);
    void releaseMutes(uint64 sch, uint64 channel);  // I left that channel: unmutes the clients we muted there
    // Settings or the Trusted List changed: unmutes the clients whom the rule of their channel now does not mute.
    void recheckMutes(const std::function<GuardRule(uint64 sch, uint64 channel)>& ruleNow);
    void releaseAllMutes();  // plugin shutdown / unload: no local mute of ours stays behind
    void forgetServer(uint64 sch);  // connection closed: client ids are no longer valid

  private:
    static constexpr int kBrakeCount = 10;  // in 30 s
    static constexpr int kBrakePauseMs = 30000;
    struct Muted {
        const ChannelGuard* by = nullptr;
        uint64 sch = 0;
        anyID client = 0;
        uint64 channel = 0;
        QString uid;  // to tell the client apart from a newcomer with a reused ID
        bool seen = false;  // TeamSpeak showed them as muted
        bool left = false;  // out of `channel`: unmuted in a moment, unless they came into another one that mutes
    };
    // What the rule does with `c`, who is in ev.newChannel now.
    void apply(const ClientMoveEvent& ev, const GuardRule& rule, GuardAction action, const ClientInfo& c);
    // Somebody keeps coming back at once (an AFK bot, a plugin of theirs): true = nothing now, they are looked at again
    // after a pause.
    bool braked(const ClientMoveEvent& ev, const QString& key, const ClientInfo& c, const QString& channelName);
    // `fallback` (0 = none): where to when the server refuses `channel` (deleted, full, a password).
    void moveTo(uint64 sch, anyID client, const QString& uid, const QString& nick, uint64 guarded, uint64 channel, uint64 fallback = 0);
    // `otherwise` (may be empty): another try after a refusal; the failure is only printed when it returns false.
    void send(uint64 sch, std::function<QString(const QString& error)> failure, std::function<unsigned(const QByteArray& rc)> cmd,
              std::function<bool()> otherwise = {});
    void setMuted(uint64 sch, anyID client, bool muted);
    static bool isOver(const Muted& m, const GuardRule& ruleNow);  // that rule mutes them no more
    void releaseMutesIf(const std::function<bool(const Muted&)>& over);

    Module* owner_;
    QString label_;
    RateLimiter messageLimit_{10000};
    RateLimiter errorLimit_{30000};
    RepeatCounter repeats_{3, 300000};
    AntiMoveBrake brake_{kBrakeCount, 30000, kBrakePauseMs};
    QHash<QString, ClientMoveEvent> waiting_;  // brake key -> how they came in last, for the end of the pause
    bool afterPause_ = false;                  // looking at one of them again: no new join
    // The mutes of both guards: one takes over what the other one muted, and neither takes it for a mute of mine.
    static inline QList<Muted> muted_;
};

}  // namespace doa
