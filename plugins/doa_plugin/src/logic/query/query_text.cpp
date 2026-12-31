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
#include "logic/query/query_text.h"

#include <QStringList>

#include <algorithm>

namespace doa {

namespace {
// (character, escape letter) pairs of the ServerQuery protocol
const QList<QPair<QChar, QChar>>& table()
{
    static const QList<QPair<QChar, QChar>> t = {{QLatin1Char('\\'), QLatin1Char('\\')}, {QLatin1Char('/'), QLatin1Char('/')},
                                                 {QLatin1Char(' '), QLatin1Char('s')},   {QLatin1Char('|'), QLatin1Char('p')},
                                                 {QChar(7), QLatin1Char('a')},           {QChar(8), QLatin1Char('b')},
                                                 {QChar(12), QLatin1Char('f')},          {QLatin1Char('\n'), QLatin1Char('n')},
                                                 {QLatin1Char('\r'), QLatin1Char('r')},  {QLatin1Char('\t'), QLatin1Char('t')},
                                                 {QChar(11), QLatin1Char('v')}};
    return t;
}
}  // namespace

QString queryEscape(const QString& s)
{
    QString out;
    out.reserve(s.size() * 2);
    for (const QChar c : s) {
        bool done = false;
        for (const auto& [plain, letter] : table())
            if (c == plain) {
                out += QLatin1Char('\\');
                out += letter;
                done = true;
                break;
            }
        if (!done)
            out += c;
    }
    return out;
}

QString queryUnescape(const QString& s)
{
    QString out;
    out.reserve(s.size());
    for (int i = 0; i < s.size(); ++i) {
        if (s.at(i) != QLatin1Char('\\') || i + 1 >= s.size()) {
            out += s.at(i);
            continue;
        }
        const QChar letter = s.at(++i);
        bool done = false;
        for (const auto& [plain, l] : table())
            if (letter == l) {
                out += plain;
                done = true;
                break;
            }
        if (!done)
            out += letter;
    }
    return out;
}

QList<QHash<QString, QString>> parseItems(const QString& line)
{
    QList<QHash<QString, QString>> items;
    for (const QString& item : line.split(QLatin1Char('|'))) {
        QHash<QString, QString> h;
        for (const QString& token : item.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            const int eq = token.indexOf(QLatin1Char('='));
            if (eq < 0)
                h.insert(token, QString());
            else
                h.insert(token.left(eq), queryUnescape(token.mid(eq + 1)));
        }
        items << h;
    }
    return items;
}

std::optional<QueryError> parseErrorLine(const QString& line)
{
    if (!line.startsWith(QLatin1String("error ")))
        return std::nullopt;
    const QHash<QString, QString> h = parseItems(line.mid(6)).value(0);
    return QueryError{h.value(QStringLiteral("id")).toInt(), h.value(QStringLiteral("msg"))};
}

namespace {
// A "login" command with its password replaced; any other command unchanged.
QString replaceLoginPassword(const QString& command, const QString& replacement)
{
    const QStringList parts = command.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (parts.isEmpty() || parts.first().compare(QLatin1String("login"), Qt::CaseInsensitive) != 0)
        return command;
    const QLatin1String key("client_login_password=");
    if (std::any_of(parts.cbegin(), parts.cend(), [key](const QString& p) { return p.startsWith(key, Qt::CaseInsensitive); })) {
        QStringList out;
        for (const QString& p : parts)
            out << (p.startsWith(key, Qt::CaseInsensitive) ? p.left(key.size()) + replacement : p);
        return out.join(QLatin1Char(' '));
    }
    if (parts.size() < 3)
        return command;  // no password typed
    return parts.at(0) + QLatin1Char(' ') + parts.at(1) + QLatin1Char(' ') + replacement;
}
}  // namespace

QString maskSecrets(const QString& command) { return replaceLoginPassword(command, QStringLiteral("********")); }

QString historyEntry(const QString& command) { return replaceLoginPassword(command, QString()); }

}  // namespace doa
