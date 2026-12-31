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
#include "ts3common/ts3.hpp"

namespace ts3 {
namespace {
TS3Functions g_funcs{};
bool         g_hasFuncs = false;
std::string  g_logChannel;
std::string  g_pluginId;
}  // namespace

void setFunctions(const TS3Functions& funcs, std::string_view logChannel)
{
    g_funcs      = funcs;
    g_hasFuncs   = true;
    g_logChannel = logChannel;
}

const TS3Functions& api() { return g_funcs; }

void setPluginId(const char* id) { g_pluginId = id ? id : ""; }

const std::string& pluginId() { return g_pluginId; }

void log(LogLevel level, std::string_view message, uint64 serverConnectionHandlerID)
{
    if (!g_hasFuncs || !g_funcs.logMessage)
        return;
    const std::string msg(message);
    g_funcs.logMessage(msg.c_str(), level, g_logChannel.c_str(), serverConnectionHandlerID);
}

void printToCurrentTab(std::string_view message)
{
    if (!g_hasFuncs || !g_funcs.printMessageToCurrentTab)
        return;
    const std::string msg(message);
    g_funcs.printMessageToCurrentTab(msg.c_str());
}

void freeMemory(void* ts3AllocatedMemory)
{
    // before setFunctions the table is empty: leaking is better than calling a null pointer
    if (ts3AllocatedMemory && g_hasFuncs && g_funcs.freeMemory)
        g_funcs.freeMemory(ts3AllocatedMemory);
}

std::string takeString(char* ts3AllocatedString)
{
    if (!ts3AllocatedString)
        return {};
    std::string result(ts3AllocatedString);
    freeMemory(ts3AllocatedString);
    return result;
}

std::string errorMessage(unsigned int errorCode)
{
    char* msg = nullptr;
    if (g_hasFuncs && g_funcs.getErrorMessage && g_funcs.getErrorMessage(errorCode, &msg) == ERROR_ok)
        return takeString(msg);
    return "error " + std::to_string(errorCode);
}

bool check(unsigned int errorCode, std::string_view what, uint64 serverConnectionHandlerID)
{
    if (errorCode == ERROR_ok)
        return true;
    std::string text(what);
    text += " failed: ";
    text += errorMessage(errorCode);
    logError(text, serverConnectionHandlerID);
    return false;
}

}  // namespace ts3
