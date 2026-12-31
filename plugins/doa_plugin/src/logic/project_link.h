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

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>
#include <QUrl>

namespace doa {

// An address of the project that can move. The plugin knows where it is (`own`), but asks the developer's own server first
// (modules/settings/moved_links.h), so an installed copy still finds it after an account or the repository was renamed or moved.
// `name` is the one on the server: installed copies ask for it for ever, so never change or drop one.
struct ProjectLink {
    QString name;
    QString own;
};

inline ProjectLink sourceCodeLink() { return {QStringLiteral("doa-plugin-source-code"), QStringLiteral("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3")}; }
// the developer on GitHub (a name the developer's other programs ask for too)
inline ProjectLink profileLink() { return {QStringLiteral("github"), QStringLiteral("https://github.com/huseyinymk")}; }
// GitHub's answer about the newest release
inline ProjectLink updatesLink() { return {QStringLiteral("doa-plugin-updates"), QStringLiteral("https://api.github.com/repos/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest")}; }

// The server is asked at this address with the name behind it.
inline QString linkServer() { return QStringLiteral("https://yamakoglu.com/r/"); }

// The developer's page about the projects, on that server itself: nothing to ask.
inline QString developerSite() { return QStringLiteral("https://yamakoglu.com/my-projects"); }

// An address the plugin would open and show, else empty: encrypted, no user name in front of the host (it can look like
// another host), no quotes, brackets or spaces (HTML, BBCode).
inline QString acceptedAddress(const QString& address)
{
    static const QRegularExpression plain(QStringLiteral("\\Ahttps://[A-Za-z0-9.-]+(?::[0-9]{1,5})?(?:[/?#][A-Za-z0-9/?#:@!$&()*+,;=._~%-]*)?\\z"));
    return address.size() <= 300 && plain.match(address).hasMatch() && QUrl(address, QUrl::StrictMode).isValid() ? address : QString();
}

// A slash at the end and upper or lower case make no other address.
inline bool sameAddress(QString one, QString other)
{
    for (QString* a : {&one, &other})
        if (a->endsWith(QLatin1Char('/')))
            a->chop(1);
    return one.compare(other, Qt::CaseInsensitive) == 0;
}

// The page people see for an address of updatesLink(): GitHub's page for its programming interface, else the address itself.
inline QString pageOf(const QString& address)
{
    static const QRegularExpression api(QStringLiteral("\\Ahttps://api\\.github\\.com/repos/([^/?#]+/[^/?#]+/releases/latest)\\z"), QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = api.match(address);
    return m.hasMatch() ? QStringLiteral("https://github.com/") + m.captured(1) : address;
}

// Where the newest version is downloaded, by the address that was asked for it and the answer: on GitHub the page above, elsewhere
// the page the answer names when it is on the same host, else the developer's page.
inline QString downloadPage(const QString& address, const QByteArray& answer)
{
    if (const QString page = pageOf(address); page != address)
        return page;
    const QString named = acceptedAddress(QJsonDocument::fromJson(answer).object().value(QStringLiteral("html_url")).toString());
    return !named.isEmpty() && QUrl(named).host() == QUrl(address).host() ? named : developerSite();
}

}  // namespace doa
