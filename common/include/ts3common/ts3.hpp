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
// Shared TeamSpeak 3 plugin helpers.
//
// Usage (inside a plugin):
//   void ts3plugin_setFunctionPointers(const TS3Functions funcs) { ts3::setFunctions(funcs, PLUGIN_NAME); }
//   void ts3plugin_registerPluginID(const char* id)               { ts3::setPluginId(id); }
//   ...
//   ts3::logInfo("ready");
//   ts3::api().requestSendChannelTextMsg(...);
#pragma once

#include <string>
#include <string_view>

// SDK headers (C)
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_errors.h"
#include "teamspeak/public_errors_rare.h"
#include "teamspeak/public_rare_definitions.h"
#include "plugin_definitions.h"
#include "ts3_functions.h"

namespace ts3 {

// Stores the function table TeamSpeak passes in and the log channel name.
void setFunctions(const TS3Functions& funcs, std::string_view logChannel);
// TeamSpeak's function table. Must not be called before setFunctions.
const TS3Functions& api();

void setPluginId(const char* id);
// The ID received in ts3plugin_registerPluginID (for sendPluginCommand / createReturnCode).
const std::string& pluginId();

// Writes to the TeamSpeak client log (%APPDATA%\TS3Client\logs\ts3client_*.log, channel = plugin name).
void log(LogLevel level, std::string_view message, uint64 serverConnectionHandlerID = 0);
inline void logInfo(std::string_view m, uint64 sch = 0) { log(LogLevel_INFO, m, sch); }
inline void logWarning(std::string_view m, uint64 sch = 0) { log(LogLevel_WARNING, m, sch); }
inline void logError(std::string_view m, uint64 sch = 0) { log(LogLevel_ERROR, m, sch); }
inline void logDebug(std::string_view m, uint64 sch = 0) { log(LogLevel_DEBUG, m, sch); }

// Writes a message to the current chat tab (visible to the local user only). Supports BBCode.
void printToCurrentTab(std::string_view message);

// Frees memory allocated by TeamSpeak (does nothing before setFunctions).
void freeMemory(void* ts3AllocatedMemory);

// Copies a C string allocated by TeamSpeak into a std::string and frees it with freeMemory.
std::string takeString(char* ts3AllocatedString);

// Turns an error code into readable text.
std::string errorMessage(unsigned int errorCode);

// Logs the error if it is not ERROR_ok; returns success as a bool.
bool check(unsigned int errorCode, std::string_view what, uint64 serverConnectionHandlerID = 0);

// Frees memory allocated by TeamSpeak (char*, anyID* arrays, etc.) at the end of the scope.
template <typename T> class Owned {
  public:
    Owned() = default;
    explicit Owned(T* p) : ptr_(p) {}
    Owned(const Owned&)            = delete;
    Owned& operator=(const Owned&) = delete;
    Owned(Owned&& o) noexcept : ptr_(o.ptr_) { o.ptr_ = nullptr; }
    Owned& operator=(Owned&& o) noexcept
    {
        if (this != &o) {
            reset();
            ptr_   = o.ptr_;
            o.ptr_ = nullptr;
        }
        return *this;
    }
    ~Owned() { reset(); }

    void reset()
    {
        if (ptr_)
            ts3::freeMemory(ptr_);
        ptr_ = nullptr;
    }
    T*  get() const { return ptr_; }
    T** out()
    {
        reset();
        return &ptr_;
    }
    explicit operator bool() const { return ptr_ != nullptr; }

  private:
    T* ptr_ = nullptr;
};

}  // namespace ts3
