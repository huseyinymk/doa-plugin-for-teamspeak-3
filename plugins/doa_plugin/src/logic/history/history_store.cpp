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
#include "logic/history/history_store.h"

#include "logic/json_fields.h"

#include <QJsonObject>

namespace doa {

namespace {
// a port 1..65535 (0 allowed only as the "unknown" default), else the default
quint16 port(const QJsonValue& v, quint16 fallback)
{
    const int p = v.toInt(fallback);
    return p >= 1 && p <= 65535 ? static_cast<quint16>(p) : fallback;
}
}  // namespace

QString historyKey(const QString& serverUid, const QString& host, quint16 port)
{
    return serverUid.isEmpty() ? QStringLiteral("%1:%2").arg(host).arg(port) : serverUid;
}

void HistoryStore::recordConnect(const HistoryEntry& seen)
{
    HistoryEntry e = seen;
    for (int i = 0; i < entries_.size(); ++i) {
        if (entries_.at(i).key != seen.key)
            continue;
        const HistoryEntry old = entries_.takeAt(i);
        e.count = old.count + 1;
        e.first = old.first.isValid() ? old.first : seen.last;
        if (e.resolvedIp.isEmpty() && old.typedHost == seen.typedHost && old.typedPort == seen.typedPort) {  // (of another address it would be wrong)
            e.resolvedIp = old.resolvedIp;
            e.resolvedPort = old.resolvedPort;
        }
        entries_.prepend(e);
        return;
    }
    e.count = 1;
    e.first = seen.last;
    entries_.prepend(e);
}

void HistoryStore::setResolved(const QString& key, const QString& typedHost, quint16 typedPort, const QString& ip, quint16 port)
{
    for (HistoryEntry& e : entries_)
        if (e.key == key && e.typedHost == typedHost && e.typedPort == typedPort) {
            e.resolvedIp = ip;
            e.resolvedPort = port;
        }
}

void HistoryStore::remove(const QString& key)
{
    for (int i = entries_.size() - 1; i >= 0; --i)
        if (entries_.at(i).key == key)
            entries_.removeAt(i);
}

QJsonArray HistoryStore::toJson() const
{
    QJsonArray a;
    for (const HistoryEntry& e : entries_)
        a.append(QJsonObject{{QStringLiteral("key"), e.key},
                             {QStringLiteral("serverName"), e.serverName},
                             {QStringLiteral("typedHost"), e.typedHost},
                             {QStringLiteral("typedPort"), e.typedPort},
                             {QStringLiteral("resolvedIp"), e.resolvedIp},
                             {QStringLiteral("resolvedPort"), e.resolvedPort},
                             {QStringLiteral("nickname"), e.nickname},
                             {QStringLiteral("count"), e.count},
                             {QStringLiteral("first"), timeToJson(e.first)},
                             {QStringLiteral("last"), timeToJson(e.last)}});
    return a;
}

HistoryStore HistoryStore::fromJson(const QJsonArray& a)
{
    HistoryStore s;
    for (const auto v : a) {
        const QJsonObject o = v.toObject();
        HistoryEntry e;
        e.key = o.value(QStringLiteral("key")).toString();
        if (e.key.isEmpty())
            continue;
        e.serverName = o.value(QStringLiteral("serverName")).toString();
        e.typedHost = o.value(QStringLiteral("typedHost")).toString();
        e.typedPort = port(o.value(QStringLiteral("typedPort")), 9987);
        e.resolvedIp = o.value(QStringLiteral("resolvedIp")).toString();
        e.resolvedPort = port(o.value(QStringLiteral("resolvedPort")), 0);
        e.nickname = o.value(QStringLiteral("nickname")).toString();
        e.count = qMax(1, o.value(QStringLiteral("count")).toInt(1));
        e.first = timeFromJson(o.value(QStringLiteral("first")));
        e.last = timeFromJson(o.value(QStringLiteral("last")));
        s.entries_.append(e);
    }
    return s;
}

}  // namespace doa
