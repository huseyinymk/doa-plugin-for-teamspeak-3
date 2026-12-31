// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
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

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>
#include <QVersionNumber>

namespace doa {

// The number in the answer about the newest release: its tag ("v1.2.3") without the "v". Empty when there is none.
// It is shown as a part of a link line, so nothing but digits and dots is accepted.
inline QString newestVersion(const QByteArray& answer)
{
    static const QRegularExpression version(QStringLiteral("\\Av?([0-9]{1,6}(?:\\.[0-9]{1,6}){1,3})\\z"));
    return version.match(QJsonDocument::fromJson(answer).object().value(QStringLiteral("tag_name")).toString()).captured(1);
}

inline bool isNewerVersion(const QString& offered, const QString& mine)
{
    return QVersionNumber::fromString(offered).normalized() > QVersionNumber::fromString(mine).normalized();  // 1.0 = 1.0.0
}

}  // namespace doa
