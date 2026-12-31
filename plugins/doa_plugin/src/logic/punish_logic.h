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

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QSet>
#include <QStringList>

namespace doa {

struct ChannelNode {
    uint64 id = 0, parent = 0;
    bool isDefault = false;
};

// Channels to delete (with force, subtrees go along) so that only the default channel and its ancestors stay:
// every channel that is not default/ancestor and whose parent is the root or an ancestor of the default channel.
QList<uint64> deletableChannels(const QList<ChannelNode>& channels);

struct BanRecord {
    uint64 id = 0;
    uint64 invokerDbId = 0;
};

// Bans that appeared since `before` and were created by me (for "Undo Last Mass Ban").
QList<uint64> newBanIds(const QSet<uint64>& before, const QList<BanRecord>& after, uint64 myDbId);

// Undo steps are labelled "ban #<id>"; returns the ids whose deletion did not succeed (kept for another try).
QList<uint64> remainingAfterUndo(const QList<uint64>& ids, const QStringList& okLabels);

// What "Undo Last Mass Ban" removes: the bans the last mass ban on each server created. Only ever the last run's: the
// record of an earlier run goes as soon as a new one starts, also when the new run's bans never become known (the ban
// list could not be read) - "undo" must not mean the run before that.
class LastMassBan {
  public:
    struct Run {
        int number = 0;  // of this session; 0 = none
        QString title;
        QDateTime when;
        QList<uint64> ids;
    };
    int started(const QString& serverUid, const QString& title, const QDateTime& when)
    {
        runs_[serverUid] = {++last_, title, when, {}};
        return last_;
    }
    // The bans of that run are known (later: the ones not removed yet). Ignored once another run started: with two tabs
    // on one server the answer for an earlier run can come after that.
    void created(const QString& serverUid, int number, const QList<uint64>& ids)
    {
        const auto it = runs_.find(serverUid);
        if (it != runs_.end() && it->number == number)
            it->ids = ids;
    }
    Run run(const QString& serverUid) const { return runs_.value(serverUid); }  // no ids: nothing to undo

  private:
    QHash<QString, Run> runs_;
    int last_ = 0;
};

// "A, B, C and 12 more": at most `max` names (each cut to 40 characters) for a confirmation text.
QString namePreview(const QStringList& names, int max);

// What Delete All Channels asks: how many channels, what happens to the clients, and at most 15 of the names.
QString deleteAllText(const QStringList& names);

// `text` with its %1 replaced by n; a plural right after it ("%1 clients", "%1 Clients") loses its s for one.
QString withCount(const QString& text, int n);

}  // namespace doa
