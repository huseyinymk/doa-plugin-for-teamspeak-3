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

#include "logic/project_link.h"

#include <QByteArray>
#include <QJsonArray>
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

// The package of a release, with what is needed to check it after the download. No address: there is none that could be checked.
struct ReleasePackage {
    QString address;
    qint64 size = 0;
    QByteArray sha256;  // hexadecimal, lower case
};

// Taken only from the repository on GitHub that was asked (`asked`: the address of the question), under the name the project gives it.
inline ReleasePackage releasePackage(const QString& asked, const QByteArray& answer)
{
    static const QRegularExpression digest(QStringLiteral("\\Asha256:([0-9a-f]{64})\\z"));
    const QString page = pageOf(asked);
    if (page == asked)
        return {};
    const QJsonObject release = QJsonDocument::fromJson(answer).object();
    const QString name = QStringLiteral("doa_plugin-%1.ts3_plugin").arg(newestVersion(answer));
    const QString wanted = page.left(page.lastIndexOf(QLatin1Char('/'))) + QStringLiteral("/download/%1/%2").arg(release.value(QStringLiteral("tag_name")).toString(), name);
    for (const QJsonValue& v : release.value(QStringLiteral("assets")).toArray()) {
        const QJsonObject asset = v.toObject();
        const QString address = asset.value(QStringLiteral("browser_download_url")).toString();
        const qint64 size = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble());
        const QString sha256 = digest.match(asset.value(QStringLiteral("digest")).toString()).captured(1);
        if (asset.value(QStringLiteral("name")).toString() == name && address.compare(wanted, Qt::CaseInsensitive) == 0 && size > 0 && size <= 64 * 1024 * 1024 && !sha256.isEmpty())
            return {address, size, sha256.toLatin1()};
    }
    return {};
}

// What is new in the release (Markdown), without how to install it by hand. Pictures become links: showing the text loads nothing.
inline QString releaseNotes(const QByteArray& answer)
{
    QString notes = QJsonDocument::fromJson(answer).object().value(QStringLiteral("body")).toString();
    notes.replace(QLatin1String("\r\n"), QLatin1String("\n")).replace(QLatin1String("!["), QLatin1String("["));
    return notes.left(notes.indexOf(QLatin1String("\n## Install"))).trimmed().left(20000);
}

}  // namespace doa
