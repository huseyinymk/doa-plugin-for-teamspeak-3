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

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <optional>

namespace doa {

// Auto Reply settings (global "autoReply").
struct AutoReplyConfig {
    bool enabled = false;
    bool privateMsgs = true, pokes = true;
    bool onlyWhileAway = true;
    QString awayText = QStringLiteral("I am away since {time} ({duration}); I will answer when I am back.");
    QString normalText;  // "always" mode while not away
    bool oncePerAway = false;
    bool exemptTrusted = true;

    QJsonObject toJson() const;
    static AutoReplyConfig fromJson(const QJsonObject& o);
};

struct AutoReplyInput {
    bool poke = false;
    bool fromMyself = false;  // one of my own tabs
    bool fromQuery = false;   // ServerQuery client
    bool blocked = false;     // hidden by the Spam Blocker
    bool trusted = false;
};

// The reply text (placeholders not filled yet), or empty = no reply.
QString autoReplyText(const AutoReplyConfig& c, bool away, const AutoReplyInput& in);

// At most one reply per sender per 30 s (two auto-replying clients cannot loop); optionally once per away period.
class AutoReplyGate {
  public:
    bool allow(const QString& uid, qint64 nowMs, bool oncePerAway);
    void newAwayPeriod() { repliedWhileAway_.clear(); }
    int size() const { return static_cast<int>(last_.size()); }

  private:
    QHash<QString, qint64> last_;
    QSet<QString> repliedWhileAway_;
};

// On which tabs I am away and since when, by DOA's away or TeamSpeak's own. A period (for "once per away") starts when I
// go from away nowhere to away on any tab.
class AwayPeriods {
  public:
    struct Start {
        QDateTime time;   // {time} (wall clock)
        qint64 mono = 0;  // {duration}: monotonic milliseconds (monoMs())
    };
    // `now`: the start if the tab was not away before. true = a new away period started.
    bool update(quint64 tab, bool away, const Start& now);
    bool update(quint64 tab, bool away) { return update(tab, away, Start()); }
    void restart(quint64 tab, const Start& start) { away_.insert(tab, start); }  // away there since `start`, whatever was seen
    void forget(quint64 tab);                                                    // the tab disconnected
    bool anywhere() const { return !away_.isEmpty(); }
    std::optional<Start> since(quint64 tab) const;  // nothing = not away there

  private:
    QHash<quint64, Start> away_;
};

}  // namespace doa
