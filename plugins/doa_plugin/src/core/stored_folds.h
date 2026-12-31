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

#include <QList>
#include <QPair>
#include <QSqlDatabase>
#include <QString>

namespace doa {

// Search folds stored beside the text (chat log, client database) are made by searchFold(). A database whose rows
// were folded by an older version (kSearchFoldVersion; kept per table in `meta`, no row = version 1) is folded again
// once, so entries written before stay findable; afterwards opening it costs one lookup.
// `columns`: (text column, fold column) pairs of `table`, a rowid table. Only rows with text outside ASCII can fold
// differently, so only those are read.
// `changedKey` (optional): this key in `meta` becomes 1 when a first fold column changed (a full-text index of that
// column no longer fits its rows).
// Everything happens in one transaction. false: it failed, nothing was changed, and the next open tries again.
// The database needs its `meta` table (prepareMeta).
bool refoldStoredText(const QSqlDatabase& db, const QString& table, const QList<QPair<QString, QString>>& columns, const QString& changedKey = QString());

}  // namespace doa
