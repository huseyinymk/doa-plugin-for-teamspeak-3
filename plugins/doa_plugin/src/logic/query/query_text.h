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

#include <optional>

namespace doa {

// TeamSpeak ServerQuery text: escaping of values and parsing of answers.
QString queryEscape(const QString& s);
QString queryUnescape(const QString& s);

struct QueryError {
    int id = 0;
    QString msg;
};

// "error id=… msg=…" lines (nullopt for any other line).
std::optional<QueryError> parseErrorLine(const QString& line);

// "k=v k=v|k=v …": one hash per '|'-separated item, values unescaped; a bare key maps to "".
QList<QHash<QString, QString>> parseItems(const QString& line);

// A typed command as it is shown: the password of a "login" replaced by asterisks (both "login name password" and
// "login client_login_name=… client_login_password=…").
QString maskSecrets(const QString& command);
// A typed command as the Up/Down history keeps it: a login without its password (to be typed again).
QString historyEntry(const QString& command);

}  // namespace doa
