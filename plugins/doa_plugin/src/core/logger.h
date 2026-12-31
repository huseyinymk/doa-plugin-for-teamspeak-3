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

#include <QDate>
#include <QString>

namespace doa {

// Daily log files in <dir>/doa-YYYY-MM-DD.log; Warning and above are also sent to the TeamSpeak client log.
class Logger {
  public:
    enum class Level { Debug, Info, Warning, Error };

    static void init(const QString& dir, int keepDays = 14);
    static void shutdown();
    static void log(Level level, const QString& module, const QString& message);
    static QString fileNameFor(const QDate& date);
    static QString directory();
};

inline void logInfo(const QString& module, const QString& msg) { Logger::log(Logger::Level::Info, module, msg); }
inline void logWarning(const QString& module, const QString& msg) { Logger::log(Logger::Level::Warning, module, msg); }
inline void logError(const QString& module, const QString& msg) { Logger::log(Logger::Level::Error, module, msg); }
inline void logDebug(const QString& module, const QString& msg) { Logger::log(Logger::Level::Debug, module, msg); }

}  // namespace doa
