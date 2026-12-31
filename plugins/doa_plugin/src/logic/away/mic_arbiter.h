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

#include <QSet>
#include <QString>
#include <functional>

namespace doa {

// One microphone, several DOA features that want it muted (Away, Recording Alert). The first owner mutes it (if it is
// not muted already), the last one to let go unmutes it — only if DOA muted it and it is still muted. A user who
// unmutes by hand while DOA holds it wins: sync() drops every owner, so a later mute by hand is theirs too.
class MicArbiter {
  public:
    MicArbiter(std::function<bool()> isMuted, std::function<void(bool)> setMuted)
        : isMuted_(std::move(isMuted)), setMuted_(std::move(setMuted))
    {
    }
    void acquire(const QString& owner);
    void release(const QString& owner);
    // Looks at the microphone: after every update of my own client, so a manual unmute is seen when it happens. Not
    // between a disconnect and reapply(): the new connection may start with a live microphone.
    void sync();
    // After a reconnect the microphone may be live again although DOA still holds it: mute it again.
    void reapply();
    // The plugin stops: every owner lets go at once; a mute DOA made is given back (never one made by hand).
    void releaseAll();
    bool holds(const QString& owner) const { return owners_.contains(owner); }
    bool held() const { return !owners_.isEmpty(); }

  private:
    void mute();

    std::function<bool()> isMuted_;
    std::function<void(bool)> setMuted_;
    QSet<QString> owners_;
    bool mutedByUs_ = false;
    bool muteSeen_ = false;  // DOA's mute showed in TeamSpeak: a live microphone after that is a manual unmute
};

}  // namespace doa
