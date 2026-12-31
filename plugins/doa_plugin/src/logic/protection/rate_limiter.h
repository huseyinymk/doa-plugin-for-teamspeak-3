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

#include <limits>

namespace doa {

// Times are monotonic milliseconds (monoMs()). A time earlier than the last one recorded (a clock that went back)
// starts over from the new time instead of blocking for the length of the jump.

// At most one event per key within windowMs. Expired keys are dropped (once per window), so the map stays small.
class RateLimiter {
  public:
    explicit RateLimiter(qint64 windowMs) : windowMs_(windowMs) {}
    bool allow(const QString& key, qint64 nowMs)
    {
        prune(nowMs);
        auto it = last_.find(key);
        if (it != last_.end() && nowMs >= it.value() && nowMs - it.value() < windowMs_)
            return false;
        last_[key] = nowMs;
        return true;
    }
    int size() const { return static_cast<int>(last_.size()); }

  private:
    void prune(qint64 nowMs)
    {
        if (lastPrune_ != kNever && nowMs >= lastPrune_ && nowMs - lastPrune_ < windowMs_)
            return;
        lastPrune_ = nowMs;
        for (auto it = last_.begin(); it != last_.end();)
            it = nowMs - it.value() >= windowMs_ ? last_.erase(it) : std::next(it);
    }
    static constexpr qint64 kNever = std::numeric_limits<qint64>::min();
    qint64 windowMs_;
    qint64 lastPrune_ = kNever;
    QHash<QString, qint64> last_;
};

// Counts events per key inside a sliding window; hit() is true once the count exceeds maxCount. Each key keeps the
// window it was last hit with: keys with a shorter one (configure() before each hit) never cut the history of others.
class RepeatCounter {
  public:
    RepeatCounter(int maxCount, qint64 windowMs) : max_(maxCount), windowMs_(windowMs) {}
    void configure(int maxCount, qint64 windowMs)
    {
        max_ = maxCount;
        windowMs_ = windowMs;
    }
    bool hit(const QString& key, qint64 nowMs)
    {
        prune(nowMs);
        Hits& entry = hits_[key];
        entry.windowMs = windowMs_;
        QList<qint64>& times = entry.times;
        if (!times.isEmpty() && times.last() > nowMs)
            times.clear();  // hits "in the future": the clock went back
        times.append(nowMs);
        while (!times.isEmpty() && nowMs - times.first() > windowMs_)
            times.removeFirst();
        return times.size() > max_;
    }
    void reset(const QString& key) { hits_.remove(key); }
    int size() const { return static_cast<int>(hits_.size()); }

  private:
    void prune(qint64 nowMs)
    {
        if (lastPrune_ != kNever && nowMs >= lastPrune_ && nowMs - lastPrune_ < windowMs_)
            return;
        lastPrune_ = nowMs;
        for (auto it = hits_.begin(); it != hits_.end();)
            it = it->times.isEmpty() || nowMs - it->times.last() > it->windowMs ? hits_.erase(it) : std::next(it);
    }
    struct Hits {
        qint64 windowMs = 0;
        QList<qint64> times;
    };
    static constexpr qint64 kNever = std::numeric_limits<qint64>::min();
    int max_;
    qint64 windowMs_;
    qint64 lastPrune_ = kNever;
    QHash<QString, Hits> hits_;
};

}  // namespace doa
