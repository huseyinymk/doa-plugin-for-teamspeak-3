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
#include "logic/i18n.h"

#include <QList>
#include <QString>

namespace doa {

struct FollowState {
    anyID target = 0;            // 0 = not following
    QList<uint64> heading;       // channels my follow moves are on their way to, in send order (their move events
                                 // are not "I left"); the module adds one per move request, an error removes it
};

struct FollowStep {
    enum Kind { Nothing, MoveMe, Stop };
    Kind kind = Nothing;
    uint64 channel = 0;  // MoveMe
    QString reason;      // Stop
};

// What Follow does for one move event. moverIsMyTab: the mover is another of my own tabs on this server.
inline FollowStep followStep(FollowState& s, const ClientMoveEvent& ev, anyID me, uint64 myChannel, bool moverIsMyTab)
{
    if (s.target == 0 || ev.kind == ClientMoveEvent::Subscription)
        return {};
    if (ev.clientId == s.target) {
        // disconnected, timed out, kicked or banned from the server; or a new connection with their id (they left unseen)
        if (ev.newChannel == 0 || ev.oldChannel == 0)
            return {FollowStep::Stop, 0, I18N_NOOP("they left the server")};
        // where I am, or where my last follow move takes me (the target may bounce back before I arrive)
        const uint64 where = s.heading.isEmpty() ? myChannel : s.heading.last();
        if (ev.newChannel == where)
            return {};
        return {FollowStep::MoveMe, ev.newChannel, QString()};
    }
    if (ev.clientId != me)
        return {};
    if (ev.newChannel == 0)
        return {FollowStep::Stop, 0, I18N_NOOP("you left the server")};
    if (const int i = s.heading.indexOf(ev.newChannel); i >= 0) {
        s.heading.erase(s.heading.begin(), s.heading.begin() + i + 1);  // this one and any overtaken before it
        return {};
    }
    if (ev.kind == ClientMoveEvent::KickChannel)
        return {FollowStep::Stop, 0, I18N_NOOP("you were kicked from the channel")};
    if (ev.kind == ClientMoveEvent::Moved && ev.moverId != me && !moverIsMyTab)
        return {FollowStep::Stop, 0, I18N_NOOP("you were moved")};
    return {FollowStep::Stop, 0, I18N_NOOP("you changed channel")};
}

}  // namespace doa
