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
#include "logic/bans/ban_logic.h"

#include "logic/text_fold.h"

#include "logic/i18n.h"
#include "logic/info/info_format.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace doa {

namespace {
// What makes two bans the same: the four things a ban matches on.
QString banKey(const BanEntry& b)
{
    return b.ip + QChar(0x1F) + b.name + QChar(0x1F) + b.uid + QChar(0x1F) + b.mytsid;
}
}  // namespace

bool isValidMytsid(const QString& text)
{
    const QByteArray s = text.trimmed().toLatin1();
    if (s.size() != 44 || text.trimmed().size() != 44)
        return false;
    const auto decoded = QByteArray::fromBase64Encoding(s, QByteArray::AbortOnBase64DecodingErrors);
    return decoded && decoded.decoded.size() == 32;
}

uint64 remainingDuration(const BanEntry& b, qint64 nowSecs)
{
    if (b.duration == 0)
        return 0;
    const qint64 left = static_cast<qint64>(b.created + b.duration) - nowSecs;
    return left > 0 ? std::min(static_cast<uint64>(left), b.duration) : 60;
}

QString banRemaining(const BanEntry& b, qint64 nowSecs)
{
    if (b.duration == 0)
        return i18nc("ban duration", "permanent");
    const qint64 left = static_cast<qint64>(b.created + b.duration) - nowSecs;
    return left <= 0 ? i18nc("a ban that has ended", "expired") : formatDuration(left);
}

QString banSearchText(const BanEntry& b)
{
    // the separator: no match across two fields
    return searchFold(QStringList{b.ip, b.name, b.uid, b.mytsid, b.reason, b.invokerName, b.lastNickname}.join(QChar(0x1F)));
}

QJsonArray exportBans(const QList<BanEntry>& bans, qint64 nowSecs)
{
    QJsonArray a;
    for (const BanEntry& b : bans) {
        const qint64 expires = b.duration == 0 ? 0 : static_cast<qint64>(b.created + b.duration);
        if (expires != 0 && expires <= nowSecs)
            continue;  // already over
        QJsonObject o{{QStringLiteral("ip"), b.ip},
                      {QStringLiteral("name"), b.name},
                      {QStringLiteral("uid"), b.uid},
                      {QStringLiteral("reason"), b.reason},
                      {QStringLiteral("expires"), static_cast<double>(expires)}};
        if (!b.mytsid.isEmpty())
            o.insert(QStringLiteral("mytsid"), b.mytsid);
        a.append(o);
    }
    return a;
}

ImportPlan planImport(const QJsonArray& in, const QList<BanEntry>& existing, qint64 nowSecs)
{
    ImportPlan plan;
    QSet<QString> known;  // the bans here and the ones already planned (a scan per entry froze large imports)
    known.reserve(static_cast<int>(existing.size() + in.size()));
    for (const BanEntry& e : existing)
        known.insert(banKey(e));
    for (const auto v : in) {
        const QJsonObject o = v.toObject();
        BanEntry b;
        b.ip = o.value(QStringLiteral("ip")).toString();
        b.name = o.value(QStringLiteral("name")).toString();
        b.uid = o.value(QStringLiteral("uid")).toString();
        b.mytsid = o.value(QStringLiteral("mytsid")).toString();
        b.reason = o.value(QStringLiteral("reason")).toString();
        const QJsonValue exp = o.value(QStringLiteral("expires"));
        const double end = exp.toDouble(-1);
        // Never guess: an unreadable end would become a permanent ban (0.5 cut to 0), and a number beyond qint64 is
        // undefined behaviour to convert. An entry that bans nobody is counted as well, so the summary adds up.
        if ((b.ip.isEmpty() && b.name.isEmpty() && b.uid.isEmpty() && b.mytsid.isEmpty()) || !exp.isDouble() || end < 0 || end >= 9.2e18 ||
            std::floor(end) != end) {
            ++plan.invalid;
            continue;
        }
        const qint64 expires = static_cast<qint64>(end);
        if (expires != 0 && expires <= nowSecs) {
            ++plan.expired;
            continue;
        }
        b.created = static_cast<uint64>(nowSecs);
        b.duration = expires == 0 ? 0 : static_cast<uint64>(expires - nowSecs);
        const QString key = banKey(b);
        if (known.contains(key)) {
            ++plan.duplicates;
            continue;
        }
        known.insert(key);
        plan.add << b;
    }
    return plan;
}

std::optional<QJsonArray> parseBanExport(const QByteArray& data, QString* error)
{
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError) {
        *error = i18n("not a JSON file (%1 at %2)").arg(pe.errorString()).arg(pe.offset);
        return std::nullopt;
    }
    if (!doc.isArray()) {
        *error = i18n("not a list of bans (export one with Export… first)");
        return std::nullopt;
    }
    return doc.array();
}

}  // namespace doa
