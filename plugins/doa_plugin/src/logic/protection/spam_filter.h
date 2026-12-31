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

#include "logic/protection/configs.h"
#include "teamspeak/public_definitions.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace doa {

enum class MsgType { Poke, Private, Channel, Server };

// Decides whether an incoming poke/message is spam. check() records the message in the history.
// Texts and blocked words are compared folded (searchFold: case, Turkish İ/ı, Unicode NFC).
class SpamFilter {
  public:
    void setRules(const SpamConfig& c);
    const SpamConfig& rules() const { return config_; }
    // `tab`: the server tab the message arrived in (each tab has its own history: the same server message reaches
    // every tab I have on that server). `nowMs`: monotonic milliseconds (monoMs()).
    std::optional<QString> check(uint64 tab, MsgType type, const QString& senderUid, const QString& text, qint64 nowMs);
    int trackedSenders() const { return static_cast<int>(history_.size()); }  // history buckets kept (tab, type, sender)

  private:
    const SpamTypeRules& rulesFor(MsgType t) const;
    void sweep(qint64 nowMs);  // drops entries no window needs any more and empty buckets
    struct Entry {
        qint64 time;
        QString text;  // folded
    };
    SpamConfig config_;
    QStringList foldedWords_[4];  // the blocked words of each MsgType, folded once
    QHash<QString, QList<Entry>> history_;  // key: tab|type|uid
    qint64 lastSweep_ = 0;
};

}  // namespace doa
