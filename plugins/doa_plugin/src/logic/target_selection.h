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

#include "teamspeak/public_definitions.h"

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>

namespace doa {

struct TargetClient {
    anyID id = 0;
    QString uid;
    QString nickname;
    uint64 channelId = 0;
    bool trusted = false;
};

// Pure model behind the target picker: which clients are ticked.
// New entries start ticked unless trusted; upsert keeps an existing manual choice. A client ID that now belongs to
// someone else (another UID) is a new entry. Someone who left and is back (another ID, or the channel the window is about)
// is ticked or not as before. After "Select None" (setAll(false)) new entries start unticked: only who is ticked by hand.
class TargetSelection {
  public:
    void reset(const QList<TargetClient>& clients);
    void upsert(const TargetClient& c);
    void remove(anyID id);
    void setChecked(anyID id, bool checked);
    void setAll(bool checked);

    bool contains(anyID id) const { return clients_.contains(id); }
    bool isChecked(anyID id) const { return checked_.value(id, false); }
    TargetClient client(anyID id) const { return clients_.value(id); }  // empty for an unknown id
    QList<TargetClient> clients() const;  // in insertion order
    QList<anyID> checkedIds() const;      // in insertion order
    int checkedCount() const;
    int excludedCount() const { return static_cast<int>(clients_.size()) - checkedCount(); }

  private:
    QList<anyID> order_;
    QHash<anyID, TargetClient> clients_;
    QHash<anyID, bool> checked_;
    QHash<QString, bool> left_;  // UID -> ticked when they left the list
    bool newTicked_ = true;
};

}  // namespace doa
