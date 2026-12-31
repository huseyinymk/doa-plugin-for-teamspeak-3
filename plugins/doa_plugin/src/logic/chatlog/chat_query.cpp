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
#include "logic/chatlog/chat_query.h"

#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QVector>

namespace doa {

namespace {
constexpr int kMaxQueryTrigrams = 24;  // enough to narrow; the LIKE checks the whole text anyway

// Distinct trigrams of every run of letters/digits, in order of appearance (code points, so emoji and other characters
// outside the BMP count once).
QStringList trigrams(const QString& text)
{
    QStringList out;
    QSet<QString> seen;
    const QVector<uint> cps = text.toUcs4();
    int runStart = 0;
    for (int i = 0; i <= cps.size(); ++i) {
        if (i < cps.size() && QChar::isLetterOrNumber(cps.at(i)))
            continue;
        for (int s = runStart; s + 3 <= i; ++s) {
            const QString t = QString::fromUcs4(cps.constData() + s, 3);
            if (!seen.contains(t)) {
                seen.insert(t);
                out << t;
            }
        }
        runStart = i + 1;
    }
    return out;
}
}  // namespace

QString trigramDocument(const QString& folded) { return trigrams(folded).join(QLatin1Char(' ')); }

QString trigramQuery(const QString& folded)
{
    QStringList parts;
    for (const QString& t : trigrams(folded)) {
        if (parts.size() >= kMaxQueryTrigrams)
            break;
        QString q = t;
        q.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        parts << QLatin1Char('"') + q + QLatin1Char('"');
    }
    return parts.join(QLatin1Char(' '));
}

QPair<QString, QVariantList> buildChatWhere(const ChatQuery& q, bool fts, qint64 indexedTo)
{
    QStringList where;
    QVariantList binds;
    if (!q.serverUid.isEmpty()) {
        where << QStringLiteral("server_uid = ?");
        binds << q.serverUid;
    }
    if (!q.kind.isEmpty()) {
        where << QStringLiteral("kind = ?");
        binds << q.kind;
    }
    if (!q.channel.trimmed().isEmpty()) {
        where << QStringLiteral("channel_fold LIKE ? ESCAPE '\\'");
        binds << likeContains(searchFold(q.channel.trimmed()));
    }
    if (!q.person.trimmed().isEmpty()) {
        const QString p = likeContains(searchFold(q.person.trimmed()));
        where << QStringLiteral("(from_fold LIKE ? ESCAPE '\\' OR to_fold LIKE ? ESCAPE '\\' OR from_uid = ? OR to_uid = ?)");
        binds << p << p << q.person.trimmed() << q.person.trimmed();
    }
    if (!q.text.trimmed().isEmpty()) {
        const QString folded = searchFold(q.text.trimmed());
        where << QStringLiteral("text_fold LIKE ? ESCAPE '\\'");
        binds << likeContains(folded);
        const QString match = fts ? trigramQuery(folded) : QString();
        if (!match.isEmpty()) {
            if (indexedTo == std::numeric_limits<qint64>::max()) {
                where << QStringLiteral("id IN (SELECT rowid FROM chat_tri WHERE chat_tri MATCH ?)");
                binds << match;
            } else {
                where << QStringLiteral("id IN (SELECT rowid FROM chat_tri WHERE chat_tri MATCH ? UNION ALL SELECT id FROM chat WHERE id > ?)");
                binds << match << indexedTo;
            }
        }
    }
    if (q.from.isValid()) {
        where << QStringLiteral("at >= ?");
        binds << q.from.startOfDay().toMSecsSinceEpoch();
    }
    if (q.to.isValid()) {
        where << QStringLiteral("at < ?");
        binds << q.to.addDays(1).startOfDay().toMSecsSinceEpoch();
    }
    return {where.join(QStringLiteral(" AND ")), binds};
}

ChatCopy chatCopy(const ChatCopyFacts& f)
{
    if (f.mine)
        return ChatCopy::Log;  // the echo exists only in the tab that sent it
    if (f.fromMyOtherTab)  // that tab's echo is the copy; a poke has no echo, so this one is it
        return f.kind == 0 ? ChatCopy::LogAsMine : ChatCopy::Skip;
    if (f.kind == 3)  // a server message reaches every tab I have on that server
        return f.primaryTab ? ChatCopy::Log : ChatCopy::Skip;
    if (f.kind == 2)  // a channel message reaches each of my tabs in that channel
        return f.lowerTabInChannel ? ChatCopy::Skip : ChatCopy::Log;
    return ChatCopy::Log;  // private messages and pokes reach one tab
}

}  // namespace doa
