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
// Hello World - TeamSpeak 3 plugin template.
//
// New plugin: copy this folder to plugins/<new_name>/ and change the target name and
// details in CMakeLists.txt. For the signatures of other ts3plugin_* functions you need,
// see third_party/ts3client-pluginsdk/src/plugin.h (example use: plugin.c).

#include "ts3common/ts3.hpp"

#include "plugin.h"       // SDK: all ts3plugin_* export declarations (extern "C", dllexport)
#include "plugin_info.h"  // CMake: PLUGIN_NAME, PLUGIN_VERSION, ...

#include <string>

// ----------------------------------------------------------------------------
// Required functions - if one is missing, TeamSpeak does not load the plugin.
// ----------------------------------------------------------------------------

const char* ts3plugin_name() { return PLUGIN_NAME; }
const char* ts3plugin_version() { return PLUGIN_VERSION; }
int         ts3plugin_apiVersion() { return PLUGIN_API_VERSION; }
const char* ts3plugin_author() { return PLUGIN_AUTHOR; }
const char* ts3plugin_description() { return PLUGIN_DESCRIPTION; }

void ts3plugin_setFunctionPointers(const struct TS3Functions funcs) { ts3::setFunctions(funcs, PLUGIN_NAME); }

// 0 = success, 1 = failure (the plugin is unloaded again)
int ts3plugin_init()
{
    ts3::logInfo(PLUGIN_NAME " " PLUGIN_VERSION " loaded");
    return 0;
}

void ts3plugin_shutdown()
{
    // Note: windows/dialogs opened by the plugin must be closed here, or the client crashes.
    ts3::logInfo(PLUGIN_NAME " shut down");
}

// ----------------------------------------------------------------------------
// Optional functions
// ----------------------------------------------------------------------------

// When copied into the plugins folder by hand, enable automatically on first start.
int ts3plugin_requestAutoload() { return 1; }

void ts3plugin_registerPluginID(const char* id) { ts3::setPluginId(id); }

// processCommand is called when "/hello ..." is typed in chat. nullptr = no command.
const char* ts3plugin_commandKeyword() { return "hello"; }

// 0 = command handled, 1 = not handled
int ts3plugin_processCommand(uint64 serverConnectionHandlerID, const char* command)
{
    std::string nickname = "world";
    char*       nick     = nullptr;
    if (ts3::api().getClientSelfVariableAsString(serverConnectionHandlerID, CLIENT_NICKNAME, &nick) == ERROR_ok)
        nickname = ts3::takeString(nick);

    std::string reply = "[b]Hello, " + nickname + "![/b]";
    if (command && *command)
        reply += std::string(" (argument: ") + command + ")";
    ts3::printToCurrentTab(reply);
    return 0;
}

void ts3plugin_onConnectStatusChangeEvent(uint64 serverConnectionHandlerID, int newStatus, unsigned int /*errorNumber*/)
{
    if (newStatus == STATUS_CONNECTION_ESTABLISHED) {
        ts3::logInfo("Connected to the server", serverConnectionHandlerID);
        ts3::printToCurrentTab("[color=green]" PLUGIN_NAME " is active - try typing /hello.[/color]");
    }
}
