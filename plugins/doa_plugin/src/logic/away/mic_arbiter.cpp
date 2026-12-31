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
#include "logic/away/mic_arbiter.h"

namespace doa {

void MicArbiter::mute()
{
    setMuted_(true);
    mutedByUs_ = true;
    muteSeen_ = isMuted_();
}

void MicArbiter::acquire(const QString& owner)
{
    sync();
    if (!isMuted_()) {
        // a live microphone is muted for every new owner, also when another owner took it while it was muted
        // by hand and the user unmuted it since
        mute();
    } else if (owners_.isEmpty()) {
        mutedByUs_ = false;  // muted by hand: never ours to unmute
    }
    owners_.insert(owner);
}

void MicArbiter::release(const QString& owner)
{
    if (!owners_.remove(owner) || !owners_.isEmpty())
        return;
    if (mutedByUs_ && isMuted_())
        setMuted_(false);
    mutedByUs_ = false;
}

void MicArbiter::releaseAll()
{
    if (owners_.isEmpty())
        return;
    owners_.clear();
    if (mutedByUs_ && isMuted_())
        setMuted_(false);
    mutedByUs_ = false;
}

void MicArbiter::reapply()
{
    if (!owners_.isEmpty() && mutedByUs_ && !isMuted_())
        mute();
}

void MicArbiter::sync()
{
    if (owners_.isEmpty() || !mutedByUs_)
        return;
    if (isMuted_()) {
        muteSeen_ = true;
    } else if (muteSeen_) {
        owners_.clear();  // unmuted by hand: the user decides
        mutedByUs_ = false;
    }
}

}  // namespace doa
