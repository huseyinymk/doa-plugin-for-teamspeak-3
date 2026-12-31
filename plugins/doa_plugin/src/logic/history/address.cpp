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
#include "logic/history/address.h"

#include <QHostAddress>
#include <QSet>
#include <QStringList>

#include <algorithm>

namespace doa {

namespace {
quint16 portOr(const QString& text, quint16 fallback)
{
    bool ok = false;
    const uint p = text.toUInt(&ok);
    return ok && p > 0 && p <= 65535 ? static_cast<quint16>(p) : fallback;
}

// Domains under which others register theirs (the common ones; the full public suffix list has thousands).
bool isPublicSuffix(const QString& domain)
{
    static const QSet<QString> list = [] {
        const QHash<QString, QString> byCountry{
            {QStringLiteral("uk"), QStringLiteral("co org me net ltd plc ac gov sch")},
            {QStringLiteral("tr"), QStringLiteral("com net org gen web biz info tv bel edu gov k12 av dr name bbs tel")},
            {QStringLiteral("au"), QStringLiteral("com net org id asn edu gov")},
            {QStringLiteral("nz"), QStringLiteral("co net org gen geek ac")},
            {QStringLiteral("jp"), QStringLiteral("co ne or ac ad go gr")},
            {QStringLiteral("br"), QStringLiteral("com net org gov edu blog")},
            {QStringLiteral("za"), QStringLiteral("co org net web")},
            {QStringLiteral("kr"), QStringLiteral("co or ne re pe")},
            {QStringLiteral("in"), QStringLiteral("co net org firm gen ind")},
            {QStringLiteral("il"), QStringLiteral("co org net ac")},
            {QStringLiteral("at"), QStringLiteral("co or ac")},
            {QStringLiteral("hu"), QStringLiteral("co org")},
            {QStringLiteral("id"), QStringLiteral("co or web my")},
            {QStringLiteral("th"), QStringLiteral("co in or")},
            {QStringLiteral("pl"), QStringLiteral("com net org info biz waw")},
            {QStringLiteral("ua"), QStringLiteral("com net org in kiev")},
            {QStringLiteral("cn"), QStringLiteral("com net org")},
            {QStringLiteral("tw"), QStringLiteral("com net org idv")},
            {QStringLiteral("hk"), QStringLiteral("com net org idv")},
            {QStringLiteral("sg"), QStringLiteral("com net org")},
            {QStringLiteral("my"), QStringLiteral("com net org")},
            {QStringLiteral("ph"), QStringLiteral("com net org")},
            {QStringLiteral("vn"), QStringLiteral("com net org")},
            {QStringLiteral("mx"), QStringLiteral("com net org")},
            {QStringLiteral("ar"), QStringLiteral("com net org")},
            {QStringLiteral("co"), QStringLiteral("com net nom")},
            {QStringLiteral("pe"), QStringLiteral("com net org")},
            {QStringLiteral("ve"), QStringLiteral("com net co")},
            {QStringLiteral("es"), QStringLiteral("com org nom")},
            {QStringLiteral("pt"), QStringLiteral("com org")},
            {QStringLiteral("gr"), QStringLiteral("com net org")},
            {QStringLiteral("ro"), QStringLiteral("com org")},
            {QStringLiteral("cy"), QStringLiteral("com net org")},
            {QStringLiteral("az"), QStringLiteral("com net org")},
            {QStringLiteral("eg"), QStringLiteral("com net org")},
            {QStringLiteral("sa"), QStringLiteral("com net org")},
            {QStringLiteral("pk"), QStringLiteral("com net org")},
        };
        QSet<QString> s;
        for (auto it = byCountry.cbegin(); it != byCountry.cend(); ++it)
            for (const QString& second : it.value().split(QLatin1Char(' ')))
                s.insert(second + QLatin1Char('.') + it.key());
        return s;
    }();
    return list.contains(domain);
}

std::optional<TsdnsAnswer> parseOneAnswer(const QString& text, quint16 typedPort)
{
    const bool v6 = text.startsWith(QLatin1Char('['));
    const int end = v6 ? text.indexOf(QLatin1Char(']')) : text.indexOf(QLatin1Char(':'));
    if (v6 && end < 0)
        return std::nullopt;
    TsdnsAnswer a;
    a.ip = v6 ? text.mid(1, end - 1) : text.left(end);
    if (!isIpLiteral(a.ip) || a.ip.contains(QLatin1Char(':')) != v6)
        return std::nullopt;
    const QString port = v6 ? text.mid(end + 1) : end < 0 ? QString() : text.mid(end);  // with its ':'
    if (port.isEmpty())
        a.port = kDefaultPort;
    else if (port == QLatin1String(":$PORT"))
        a.port = typedPort;
    else
        a.port = port.startsWith(QLatin1Char(':')) ? portOr(port.mid(1), 0) : quint16(0);
    return a.port ? std::optional<TsdnsAnswer>(a) : std::nullopt;
}
}  // namespace

bool isIpLiteral(const QString& text)
{
    if (text.contains(QLatin1Char(':')))
        return QHostAddress(text).protocol() == QAbstractSocket::IPv6Protocol;
    const QStringList parts = text.split(QLatin1Char('.'));
    return parts.size() == 4 && std::all_of(parts.cbegin(), parts.cend(), [](const QString& p) {
               return !p.isEmpty() && p.size() <= 3 && std::all_of(p.cbegin(), p.cend(), [](QChar c) { return c >= QLatin1Char('0') && c <= QLatin1Char('9'); }) &&
                      p.toInt() <= 255;
           });
}

ServerAddress parseAddress(const QString& typed)
{
    ServerAddress a;
    const QString t = typed.trimmed();
    if (t.startsWith(QLatin1Char('['))) {  // [IPv6]:port
        const int close = t.indexOf(QLatin1Char(']'));
        a.host = t.mid(1, close > 0 ? close - 1 : -1);
        if (close > 0 && t.mid(close + 1).startsWith(QLatin1Char(':')))
            a.port = portOr(t.mid(close + 2), a.port);
    } else if (t.count(QLatin1Char(':')) == 1) {  // host:port (IPv6 has several colons)
        a.host = t.section(QLatin1Char(':'), 0, 0);
        a.port = portOr(t.section(QLatin1Char(':'), 1), a.port);
    } else {
        a.host = t;
    }
    a.host = a.host.toLower();
    a.isIp = isIpLiteral(a.host);
    return a;
}

QString tsdnsDomain(const QString& host)
{
    if (isIpLiteral(host))
        return {};
    const QStringList labels = host.toLower().split(QLatin1Char('.'), Qt::SkipEmptyParts);
    const int n = static_cast<int>(labels.size());
    if (n < 2)
        return {};
    const QString two = labels.mid(n - 2).join(QLatin1Char('.'));
    if (!isPublicSuffix(two))
        return two;
    return n < 3 ? QString() : labels.at(n - 3) + QLatin1Char('.') + two;
}

std::optional<TsdnsAnswer> parseTsdnsAnswer(const QString& answer, quint16 typedPort)
{
    std::optional<TsdnsAnswer> first;
    for (const QString& part : answer.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        const auto a = parseOneAnswer(part, typedPort);
        if (a && !a->ip.contains(QLatin1Char(':')))
            return a;
        if (a && !first)
            first = a;
    }
    return first;
}

}  // namespace doa
