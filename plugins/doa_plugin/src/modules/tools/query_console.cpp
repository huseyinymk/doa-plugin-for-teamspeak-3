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
#include "modules/tools/query_console.h"

#include "core/secret_store.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/protection/context.h"
#include "ui/query_console_window.h"

#include <QJsonObject>

namespace doa {

QList<MenuItemSpec> QueryConsoleModule::menuItems()
{
    return {{PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Query Console…"), I18N_NOOP("Tools"), false,
             [](uint64 sch, uint64) { QueryConsoleWindow::open(sch); }}};
}

bool QueryConsoleModule::savedLogin(const QString& serverUid, QueryLogin* out)
{
    const QJsonObject o = prot::globalSection(QStringLiteral("queryConsole")).value(QStringLiteral("servers")).toObject().value(serverUid).toObject();
    if (o.isEmpty())
        return false;
    out->host = o.value(QStringLiteral("host")).toString();
    out->queryPort = o.value(QStringLiteral("queryPort")).toInt();
    out->serverPort = o.value(QStringLiteral("serverPort")).toInt();
    out->login = o.value(QStringLiteral("login")).toString();
    out->password = unprotectSecret(QByteArray::fromBase64(o.value(QStringLiteral("password")).toString().toLatin1()));
    return true;
}

void QueryConsoleModule::forgetLogin(const QString& serverUid)
{
    QJsonObject section = prot::globalSection(QStringLiteral("queryConsole"));
    QJsonObject servers = section.value(QStringLiteral("servers")).toObject();
    if (!servers.contains(serverUid))
        return;
    servers.remove(serverUid);
    section[QStringLiteral("servers")] = servers;
    prot::saveGlobalSection(QStringLiteral("queryConsole"), section, false);  // (merged with the stored one, the login would stay)
}

void QueryConsoleModule::saveLogin(const QString& serverUid, const QueryLogin& l)
{
    QJsonObject section = prot::globalSection(QStringLiteral("queryConsole"));
    QJsonObject servers = section.value(QStringLiteral("servers")).toObject();
    QJsonObject o = servers.value(serverUid).toObject();
    if (!l.host.isEmpty())
        o[QStringLiteral("host")] = l.host;
    if (l.queryPort)
        o[QStringLiteral("queryPort")] = l.queryPort;
    if (l.serverPort)
        o[QStringLiteral("serverPort")] = l.serverPort;
    if (!l.login.isEmpty())
        o[QStringLiteral("login")] = l.login;
    o[QStringLiteral("password")] = QString::fromLatin1(protectSecret(l.password).toBase64());
    servers[serverUid] = o;
    section[QStringLiteral("servers")] = servers;
    prot::saveGlobalSection(QStringLiteral("queryConsole"), section);
}

void QueryConsoleModule::onQueryLoginPassword(uint64 sch, const QString& password)
{
    ServerState& st = Plugin::instance().state();
    const QString uid = st.serverUid(sch);
    if (uid.isEmpty() || password.isEmpty())
        return;
    QueryLogin l;
    const bool had = savedLogin(uid, &l);
    const QString nick = prot::myNick(sch);  // TeamSpeak's dialog suggests the nickname as login name
    if (had && !l.login.isEmpty() && l.login != nick) {
        // Another login is saved (e.g. serveradmin): its password must not be replaced by this one.
        printToTab(sch, i18n("TeamSpeak created a ServerQuery password for %1; the saved Query Console login \"%2\" was kept.").arg(nick, l.login));
        return;
    }
    l.password = password;
    l.login = nick;
    saveLogin(uid, l);
    QueryConsoleWindow::loginSaved(uid);
    printToTab(sch, i18n("DOA Plugin saved the ServerQuery password for %1 (DOA Plugin > Tools > Query Console).").arg(st.serverName(sch)));
}

}  // namespace doa
