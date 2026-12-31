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
#include "logic/info/info_format.h"

#include "logic/i18n.h"

#include <QStringList>

namespace doa {

QList<InfoField> channelFields()
{
    return {{QStringLiteral("channel.id"), I18N_NOOP("Channel ID")},
            {QStringLiteral("channel.parent"), I18N_NOOP("Parent channel ID")},
            {QStringLiteral("channel.order"), I18N_NOOP("Sort order (after ID)")},
            {QStringLiteral("channel.codec"), I18N_NOOP("Codec")},
            {QStringLiteral("channel.talkPower"), I18N_NOOP("Needed talk power")},
            {QStringLiteral("channel.maxClients"), I18N_NOOP("Client limit")},
            {QStringLiteral("channel.password"), I18N_NOOP("Password")},
            {QStringLiteral("channel.type"), I18N_NOOP("Type")},
            {QStringLiteral("channel.deleteDelay"), I18N_NOOP("Delete delay")},
            {QStringLiteral("channel.icon"), I18N_NOOP("Icon ID")}};
}

QList<InfoField> clientFields()
{
    return {{QStringLiteral("client.id"), I18N_NOOP("Client ID")},
            {QStringLiteral("client.dbId"), I18N_NOOP("Database ID")},
            {QStringLiteral("client.uid"), I18N_NOOP("Unique ID")},
            {QStringLiteral("client.serverGroups"), I18N_NOOP("Server groups")},
            {QStringLiteral("client.channelGroup"), I18N_NOOP("Channel group")},
            {QStringLiteral("client.version"), I18N_NOOP("Version")},
            {QStringLiteral("client.country"), I18N_NOOP("Country")},
            {QStringLiteral("client.ip"), I18N_NOOP("IP")},
            {QStringLiteral("client.connected"), I18N_NOOP("Connected for")},
            {QStringLiteral("client.idle"), I18N_NOOP("Idle for")},
            {QStringLiteral("client.totalConnections"), I18N_NOOP("Total connections")},
            {QStringLiteral("client.created"), I18N_NOOP("First connected")},
            {QStringLiteral("client.lastConnected"), I18N_NOOP("Last connected")},
            {QStringLiteral("client.talkPower"), I18N_NOOP("Talk power")},
            {QStringLiteral("client.talker"), I18N_NOOP("Talker / priority speaker")},
            {QStringLiteral("client.badges"), I18N_NOOP("Badges")},
            {QStringLiteral("client.metadata"), I18N_NOOP("Metadata")}};
}

QList<InfoField> serverFields()
{
    return {{QStringLiteral("server.uid"), I18N_NOOP("Server unique ID")},
            {QStringLiteral("server.address"), I18N_NOOP("Address")},
            {QStringLiteral("server.version"), I18N_NOOP("Server version")},
            {QStringLiteral("server.uptime"), I18N_NOOP("Uptime")},
            {QStringLiteral("server.clients"), I18N_NOOP("Clients")},
            {QStringLiteral("server.created"), I18N_NOOP("Created")},
            {QStringLiteral("server.defaultGroups"), I18N_NOOP("Default groups")},
            {QStringLiteral("server.antiFlood"), I18N_NOOP("Anti-flood")},
            {QStringLiteral("server.minVersion"), I18N_NOOP("Minimum client version")}};
}

QString formatDuration(qint64 seconds)
{
    if (seconds < 0)
        seconds = 0;
    const qint64 d = seconds / 86400, h = seconds % 86400 / 3600, m = seconds % 3600 / 60, s = seconds % 60;
    if (d > 0)
        return i18n("%1d %2h %3m").arg(d).arg(h).arg(m);
    if (h > 0)
        return i18n("%1h %2m").arg(h).arg(m);
    if (m > 0)
        return i18n("%1m %2s").arg(m).arg(s);
    return i18n("%1s").arg(s);
}

QString hostWithPort(const QString& host, quint16 port)
{
    const bool bare6 = host.contains(QLatin1Char(':')) && !host.startsWith(QLatin1Char('['));
    return (bare6 ? QStringLiteral("[%1]:%2") : QStringLiteral("%1:%2")).arg(host, QString::number(port));
}

QString renderInfo(const QList<InfoField>& fields, const QHash<QString, QString>& values, const QSet<QString>& enabled)
{
    QStringList lines;
    for (const InfoField& f : fields) {
        const QString v = values.value(f.key);
        if (enabled.contains(f.key) && !v.isEmpty())
            lines << QStringLiteral("%1: %2").arg(i18n(f.label), v);
    }
    return lines.join(QLatin1Char('\n'));
}

}  // namespace doa
