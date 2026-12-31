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
#include <QString>
#include <QStringList>

namespace doa {

// A selected row of TeamSpeak's server tree: type (role 256: 0 server, 1 channel, 2 client), id (257), name (258), and
// the UID that client had when it was selected ("" = not known).
struct SelectedRow {
    int type = 0;
    uint64 id = 0;
    QString name, uid;
};

struct KnownClient {
    QString nickname, uid;
};

struct SelectionMap {
    QList<anyID> ids;        // the clients to move: not me, each once
    int matched = 0;         // client rows whose id TeamSpeak knows under the same nickname (me included)
    QStringList mismatched;  // names of rows whose id TeamSpeak knows under another nickname (left out)
};

// The clients to move for a tree selection: client rows only, and only those TeamSpeak knows with the same nickname
// (`known`: the clients on the server now, query clients left out). Clients that left meanwhile are skipped, also when
// somebody else has their id now (another UID).
SelectionMap mapSelection(const QList<SelectedRow>& rows, const QHash<anyID, KnownClient>& known, anyID me);

// The tree itself cannot be trusted (e.g. its roles changed in a TeamSpeak update): several selected rows and not one
// of them matched. A single mismatch is a client who renamed at the wrong moment: that row is only skipped.
bool selectionUntrusted(const SelectionMap& m);

// The rows with the names the tree shows now (`current`: id -> name of every client row); a row whose client is not in
// the tree any more keeps its name.
QList<SelectedRow> withCurrentNames(QList<SelectedRow> rows, const QHash<uint64, QString>& current);

}  // namespace doa
