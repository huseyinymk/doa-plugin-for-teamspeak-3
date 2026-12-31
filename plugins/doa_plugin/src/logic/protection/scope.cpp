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
#include "logic/protection/scope.h"

#include <QJsonArray>

namespace doa {

QJsonObject ServerScope::toJson() const
{
    return {{QStringLiteral("all"), all}, {QStringLiteral("servers"), QJsonArray::fromStringList(servers)}};
}

ServerScope ServerScope::fromJson(const QJsonObject& o)
{
    ServerScope s;
    s.all = o.value(QStringLiteral("all")).toBool(true);
    for (const auto v : o.value(QStringLiteral("servers")).toArray())
        s.servers << v.toString();
    return s;
}

}  // namespace doa
