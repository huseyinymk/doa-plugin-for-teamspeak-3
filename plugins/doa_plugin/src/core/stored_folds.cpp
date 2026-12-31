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
#include "core/stored_folds.h"

#include "core/logger.h"
#include "core/sqlite_db.h"
#include "logic/text_fold.h"

#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace doa {

bool refoldStoredText(const QSqlDatabase& db, const QString& table, const QList<QPair<QString, QString>>& columns, const QString& changedKey)
{
    if (!db.isOpen() || columns.isEmpty())
        return false;
    const QString key = table + QStringLiteral("_fold");
    if (metaValue(db, key) >= kSearchFoldVersion)
        return true;

    const auto fail = [&](const QSqlError& e) {
        logError(QStringLiteral("db"), QStringLiteral("Refolding %1 failed: %2").arg(table, e.text()));
        return false;  // the transaction is rolled back
    };
    QStringList select, where, set;
    for (const auto& c : columns) {
        select << c.first << c.second;
        where << QStringLiteral("%1 GLOB ?").arg(c.first);
        set << QStringLiteral("%1 = ?").arg(c.second);
    }
    struct Row {
        qint64 id;
        QStringList folds;
    };
    QList<Row> rows;
    bool firstChanged = false;
    SqliteTransaction t(db);
    if (!t.active())
        return fail(t.error());
    {
        QSqlQuery sel(db);
        sel.setForwardOnly(true);
        sel.prepare(QStringLiteral("SELECT rowid, %1 FROM %2 WHERE %3").arg(select.join(QStringLiteral(", ")), table, where.join(QStringLiteral(" OR "))));
        for (int i = 0; i < columns.size(); ++i)
            sel.addBindValue(QStringLiteral("*[^\x01-\x7f]*"));  // any character outside ASCII
        if (!sel.exec())
            return fail(sel.lastError());
        while (sel.next()) {
            Row r{sel.value(0).toLongLong(), {}};
            bool changed = false;
            for (int i = 0; i < columns.size(); ++i) {
                const QString fold = searchFold(sel.value(1 + 2 * i).toString());
                changed = changed || fold != sel.value(2 + 2 * i).toString();
                r.folds << fold;
            }
            if (changed) {
                firstChanged = firstChanged || r.folds.first() != sel.value(2).toString();
                rows.append(r);
            }
        }
        if (sel.lastError().isValid())  // stopped before the last row
            return fail(sel.lastError());
    }
    {
        QSqlQuery up(db);
        up.prepare(QStringLiteral("UPDATE %1 SET %2 WHERE rowid = ?").arg(table, set.join(QStringLiteral(", "))));
        for (const Row& r : std::as_const(rows)) {
            for (const QString& f : r.folds)
                up.addBindValue(f);
            up.addBindValue(r.id);
            if (!up.exec())
                return fail(up.lastError());
        }
    }
    QSqlError metaError;
    if (!setMetaValue(db, key, kSearchFoldVersion, &metaError) || (firstChanged && !changedKey.isEmpty() && !setMetaValue(db, changedKey, 1, &metaError)))
        return fail(metaError);
    if (!t.commit())
        return fail(t.error());
    if (!rows.isEmpty())
        logInfo(QStringLiteral("db"), QStringLiteral("Search text of %1 rows in %2 updated for the new search folding").arg(rows.size()).arg(table));
    return true;
}

}  // namespace doa
