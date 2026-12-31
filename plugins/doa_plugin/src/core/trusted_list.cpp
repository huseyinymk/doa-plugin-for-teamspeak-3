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
#include "core/trusted_list.h"

#include "core/hub.h"
#include "logic/json_fields.h"

#include <QJsonArray>

namespace doa {
namespace {
const QString kTrusted = QStringLiteral("trusted");
const QString kClients = QStringLiteral("clients");
}  // namespace

bool TrustedList::isTrusted(const QString& serverUid, const ClientIdentity& c) const
{
    if (!c.uid.isEmpty() && containsClient(c.uid))
        return true;
    const QList<uint64> sg = serverGroups(serverUid);
    for (uint64 g : c.serverGroups)
        if (sg.contains(g))
            return true;
    return c.channelGroup != 0 && channelGroups(serverUid).contains(c.channelGroup);
}

bool TrustedList::containsClient(const QString& uid) const
{
    return store_.global().value(kTrusted).toObject().value(kClients).toObject().contains(uid);
}

void TrustedList::addClient(const QString& uid, const QString& nickname)
{
    QJsonObject g = store_.global();
    QJsonObject trusted = g.value(kTrusted).toObject();
    QJsonObject clients = trusted.value(kClients).toObject();
    clients[uid] = nickname;
    trusted[kClients] = clients;
    g[kTrusted] = trusted;
    store_.setGlobal(g);
    store_.save();
    emit Hub::instance().trustedClientChanged(uid, nickname, true);
}

void TrustedList::removeClient(const QString& uid)
{
    QJsonObject g = store_.global();
    QJsonObject trusted = g.value(kTrusted).toObject();
    QJsonObject clients = trusted.value(kClients).toObject();
    clients.remove(uid);
    trusted[kClients] = clients;
    g[kTrusted] = trusted;
    store_.setGlobal(g);
    store_.save();
    emit Hub::instance().trustedClientChanged(uid, QString(), false);
}

bool TrustedList::toggleClient(const QString& uid, const QString& nickname)
{
    if (containsClient(uid)) {
        removeClient(uid);
        return false;
    }
    addClient(uid, nickname);
    return true;
}

QList<QPair<QString, QString>> TrustedList::clients() const
{
    QList<QPair<QString, QString>> out;
    const QJsonObject clients = store_.global().value(kTrusted).toObject().value(kClients).toObject();
    for (auto it = clients.begin(); it != clients.end(); ++it)
        out.append({it.key(), it.value().toString()});
    return out;
}

QList<uint64> TrustedList::groups(const QString& serverUid, const char* key) const
{
    QList<uint64> out;
    for (const auto v : store_.server(serverUid).value(kTrusted).toObject().value(QLatin1String(key)).toArray())
        if (const uint64 id = jsonId(v))
            out.append(id);
    return out;
}

void TrustedList::setGroups(const QString& serverUid, const char* key, const QList<uint64>& ids)
{
    QJsonObject s = store_.server(serverUid);
    QJsonObject trusted = s.value(kTrusted).toObject();
    QJsonArray arr;
    for (uint64 id : ids)
        arr.append(static_cast<double>(id));
    trusted[QLatin1String(key)] = arr;
    s[kTrusted] = trusted;
    store_.setServer(serverUid, s);
    store_.save();
}

QList<uint64> TrustedList::serverGroups(const QString& serverUid) const { return groups(serverUid, "serverGroups"); }
void TrustedList::setServerGroups(const QString& serverUid, const QList<uint64>& ids) { setGroups(serverUid, "serverGroups", ids); }
QList<uint64> TrustedList::channelGroups(const QString& serverUid) const { return groups(serverUid, "channelGroups"); }
void TrustedList::setChannelGroups(const QString& serverUid, const QList<uint64>& ids) { setGroups(serverUid, "channelGroups", ids); }

}  // namespace doa
