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

#include <QHash>
#include <QList>
#include <QString>

namespace doa {

// Anti Move's loop brake: another automatic mover (an AFK bot, a second plugin) that keeps moving me would make
// Anti Move fight it forever. More than `maxReturns` returns within `windowMs` pause Anti Move for `pauseMs` (per key,
// i.e. per server tab).
class AntiMoveBrake {
  public:
    enum Result {
        Return,     // go back
        PausedNow,  // this return is one too many: pause starts now (tell the user once)
        Paused      // still paused: do nothing
    };

    explicit AntiMoveBrake(int maxReturns = 3, qint64 windowMs = 30000, qint64 pauseMs = 120000)
        : max_(maxReturns), windowMs_(windowMs), pauseMs_(pauseMs)
    {
    }

    Result onReturn(const QString& key, qint64 nowMs)
    {
        const auto paused = pausedUntil_.find(key);
        if (paused != pausedUntil_.end()) {
            if (nowMs < paused.value())
                return Paused;
            pausedUntil_.erase(paused);
        }
        for (auto it = returns_.begin(); it != returns_.end();)  // whoever came long ago does not count any more
            it = nowMs - it.value().last() >= windowMs_ ? returns_.erase(it) : std::next(it);
        QList<qint64>& times = returns_[key];
        while (!times.isEmpty() && nowMs - times.first() >= windowMs_)
            times.removeFirst();
        if (times.size() >= max_) {
            returns_.remove(key);
            pausedUntil_.insert(key, nowMs + pauseMs_);
            return PausedNow;
        }
        times.append(nowMs);
        return Return;
    }

    void reset(const QString& key)
    {
        returns_.remove(key);
        pausedUntil_.remove(key);
    }
    // Every key that begins like this: a connection ended.
    void forget(const QString& prefix)
    {
        for (auto it = returns_.begin(); it != returns_.end();)
            it = it.key().startsWith(prefix) ? returns_.erase(it) : std::next(it);
        for (auto it = pausedUntil_.begin(); it != pausedUntil_.end();)
            it = it.key().startsWith(prefix) ? pausedUntil_.erase(it) : std::next(it);
    }
    int size() const { return static_cast<int>(returns_.size() + pausedUntil_.size()); }

  private:
    int max_;
    qint64 windowMs_, pauseMs_;
    QHash<QString, QList<qint64>> returns_;
    QHash<QString, qint64> pausedUntil_;
};

}  // namespace doa
