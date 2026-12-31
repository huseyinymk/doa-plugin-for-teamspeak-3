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
// DEV ONLY: TeamSpeak exports for the DOA test driver.
#include "driver.h"

#include "plugin.h"
#include "plugin_info.h"

#include <QDir>
#include <cstdlib>

using tk::Driver;
using tk::g_ts3;

namespace {
QString nickOf(uint64 sch)
{
    char* n = nullptr;
    if (g_ts3.getClientSelfVariableAsString(sch, CLIENT_NICKNAME, &n) != ERROR_ok)
        return {};
    const QString s = QString::fromUtf8(n);
    g_ts3.freeMemory(n);
    return s;
}
QString utf8(const char* s) { return QString::fromUtf8(s ? s : ""); }
bool isOwn(uint64 sch, anyID clientId)
{
    anyID me = 0;
    return g_ts3.getClientID(sch, &me) == ERROR_ok && me == clientId;
}
}  // namespace

const char* ts3plugin_name() { return PLUGIN_NAME; }
const char* ts3plugin_version() { return PLUGIN_VERSION; }
int ts3plugin_apiVersion() { return PLUGIN_API_VERSION; }
const char* ts3plugin_author() { return PLUGIN_AUTHOR; }
const char* ts3plugin_description() { return PLUGIN_DESCRIPTION; }
void ts3plugin_setFunctionPointers(const struct TS3Functions funcs) { g_ts3 = funcs; }
int ts3plugin_requestAutoload() { return 1; }

int ts3plugin_init()
{
    char cfg[1024] = {};
    g_ts3.getConfigPath(cfg, sizeof cfg);
    Driver::instance().start(QDir(QString::fromUtf8(cfg)).filePath("doa-testkit"));
    return 0;
}

void ts3plugin_shutdown() { Driver::instance().stop(); }

// the plugin id makes return codes: the testkit answers server requests when the server answers
void ts3plugin_registerPluginID(const char* id) { Driver::instance().setPluginId(QString::fromUtf8(id ? id : "")); }

int ts3plugin_onServerErrorEvent(uint64 sch, const char* errorMessage, unsigned int error, const char* returnCode, const char* extraMessage)
{
    return Driver::instance().onServerError(sch, error, utf8(errorMessage), utf8(returnCode), utf8(extraMessage)) ? 1 : 0;
}

int ts3plugin_onServerPermissionErrorEvent(uint64 sch, const char* errorMessage, unsigned int error, const char* returnCode, unsigned int failedPermissionID)
{
    return Driver::instance().onServerError(sch, error, utf8(errorMessage), utf8(returnCode), QStringLiteral("permission id %1").arg(failedPermissionID)) ? 1 : 0;
}

void ts3plugin_onConnectStatusChangeEvent(uint64 sch, int newStatus, unsigned int errorNumber)
{
    Driver::instance().onConnectStatus(sch, newStatus, errorNumber);
}

void ts3plugin_onNewChannelCreatedEvent(uint64 sch, uint64 channelID, uint64, anyID, const char*, const char*)
{
    char* n = nullptr;
    g_ts3.getChannelVariableAsString(sch, channelID, CHANNEL_NAME, &n);
    const QString name = QString::fromUtf8(n ? n : "");
    if (n)
        g_ts3.freeMemory(n);
    Driver::instance().onNewChannelCreated(sch, channelID, name);
}

// Event lines: every value goes in with ONE arg() call. Chained calls would also replace a "%3" inside a nickname.
int ts3plugin_onClientPokeEvent(uint64 sch, anyID, const char* pokerName, const char*, const char* message, int)
{
    if (!Driver::instance().isTestTab(sch))
        return 0;  // the user's own servers are never logged
    Driver::instance().event(QStringLiteral("POKE to=%1 from=%2 msg=%3").arg(nickOf(sch), utf8(pokerName), utf8(message)));
    return 0;
}

int ts3plugin_onTextMessageEvent(uint64 sch, anyID targetMode, anyID toID, anyID, const char* fromName, const char*, const char* message, int)
{
    if (!Driver::instance().isTestTab(sch))
        return 0;  // the user's own servers are never logged
    Driver::instance().event(QStringLiteral("TEXT mode=%1 to=%2 toId=%3 from=%4 msg=%5")
                                 .arg(QString::number(targetMode), nickOf(sch), QString::number(toID), utf8(fromName), utf8(message)));
    return 0;
}

void ts3plugin_onClientKickFromServerEvent(uint64 sch, anyID clientID, uint64, uint64, int, anyID, const char* kickerName, const char*, const char* kickMessage)
{
    if (Driver::instance().isTestTab(sch) && isOwn(sch, clientID))
        Driver::instance().event(QStringLiteral("KICKED_SERVER who=%1 by=%2 reason=%3").arg(nickOf(sch), utf8(kickerName), utf8(kickMessage)));
}

void ts3plugin_onClientKickFromChannelEvent(uint64 sch, anyID clientID, uint64, uint64, int, anyID, const char* kickerName, const char*, const char* kickMessage)
{
    if (Driver::instance().isTestTab(sch) && isOwn(sch, clientID))
        Driver::instance().event(QStringLiteral("KICKED_CHANNEL who=%1 by=%2 reason=%3").arg(nickOf(sch), utf8(kickerName), utf8(kickMessage)));
}

void ts3plugin_onClientBanFromServerEvent(uint64 sch, anyID clientID, uint64, uint64, int, anyID, const char* kickerName, const char*, uint64 time, const char* kickMessage)
{
    if (Driver::instance().isTestTab(sch) && isOwn(sch, clientID))
        Driver::instance().event(
            QStringLiteral("BANNED who=%1 by=%2 time=%3 reason=%4").arg(nickOf(sch), utf8(kickerName), QString::number(time), utf8(kickMessage)));
}

void ts3plugin_onClientMoveMovedEvent(uint64 sch, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int, anyID, const char* moverName, const char*, const char*)
{
    if (Driver::instance().isTestTab(sch) && isOwn(sch, clientID))
        Driver::instance().event(QStringLiteral("MOVED who=%1 from=%2 to=%3 by=%4")
                                     .arg(nickOf(sch), QString::number(oldChannelID), QString::number(newChannelID), utf8(moverName)));
}
