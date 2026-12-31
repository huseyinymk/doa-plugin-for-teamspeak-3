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
#include <QSet>
#include <QString>

namespace doa {

// One line of "DOA Plugin Extra Info"; key is stable (stored in settings), label is shown.
struct InfoField {
    QString key, label;
};

QList<InfoField> channelFields();
QList<InfoField> clientFields();
QList<InfoField> serverFields();

// "59s", "1m 1s", "1h 0m", "1d 1h 1m".
QString formatDuration(qint64 seconds);

// "host:port"; an IPv6 address gets its brackets: "[2001:db8::1]:9987".
QString hostWithPort(const QString& host, quint16 port);

// One "label: value" line per enabled field with a non-empty value, in field order.
QString renderInfo(const QList<InfoField>& fields, const QHash<QString, QString>& values, const QSet<QString>& enabled);

}  // namespace doa
