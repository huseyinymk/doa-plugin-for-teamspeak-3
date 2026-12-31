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
#include "core/logger.h"

#include "core/plugin.h"
#include "logic/i18n.h"
#include "plugin_info.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QRegularExpression>
#include <windows.h>

extern "C" IMAGE_DOS_HEADER __ImageBase;  // this DLL in memory (from the linker)

namespace doa {
namespace {
QMutex g_mutex;
QString g_dir;
QFile* g_file = nullptr;  // today's log, kept open (reopened when the date changes); closed in shutdown
QDate g_fileDate;

const char* levelName(Logger::Level l)
{
    switch (l) {
        case Logger::Level::Debug: return "DEBUG";
        case Logger::Level::Info: return "INFO";
        case Logger::Level::Warning: return "WARNING";
        case Logger::Level::Error: return "ERROR";
    }
    return "INFO";
}

// When this DLL was linked. (__DATE__ is the time when this file was compiled last, maybe many builds ago.)
QDateTime buildTime()
{
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(reinterpret_cast<const char*>(&__ImageBase) + __ImageBase.e_lfanew);
    return QDateTime::fromSecsSinceEpoch(nt->FileHeader.TimeDateStamp);
}

void closeFile()
{
    delete g_file;  // closes (and flushes) it
    g_file = nullptr;
}

void appendLine(const QString& line)
{
    if (g_dir.isEmpty())
        return;
    const QDate today = QDate::currentDate();
    if (!g_file || g_fileDate != today) {
        closeFile();
        auto* f = new QFile(QDir(g_dir).filePath(Logger::fileNameFor(today)));
        // unbuffered: every line reaches the file at once (a crash must not take the last lines with it)
        if (!f->open(QIODevice::Append | QIODevice::Text | QIODevice::Unbuffered)) {
            delete f;
            return;
        }
        g_file = f;
        g_fileDate = today;
    }
    g_file->seek(g_file->size());  // a second TeamSpeak process may have written to it (Qt appends at its own position)
    g_file->write((line + QLatin1Char('\n')).toUtf8());
}
}  // namespace

QString Logger::fileNameFor(const QDate& date) { return QStringLiteral("doa-%1.log").arg(date.toString(QStringLiteral("yyyy-MM-dd"))); }

QString Logger::directory()
{
    QMutexLocker lock(&g_mutex);
    return g_dir;
}

void Logger::init(const QString& dir, int keepDays)
{
    QMutexLocker lock(&g_mutex);
    closeFile();
    g_dir = dir;
    QDir d(dir);
    d.mkpath(QStringLiteral("."));
    static const QRegularExpression rx(QStringLiteral("^doa-(\\d{4}-\\d{2}-\\d{2})\\.log$"));
    const QDate cutoff = QDate::currentDate().addDays(-keepDays);
    for (const QString& name : d.entryList(QDir::Files)) {
        const auto m = rx.match(name);
        if (!m.hasMatch())
            continue;
        const QDate date = QDate::fromString(m.captured(1), QStringLiteral("yyyy-MM-dd"));
        if (date.isValid() && date < cutoff)
            d.remove(name);
    }
    appendLine(QStringLiteral("%1 ==== %2 v%3 started (built %4) ====")
                   .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), QStringLiteral(PLUGIN_NAME),
                        QStringLiteral(PLUGIN_VERSION), buildTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))));
}

void Logger::shutdown()
{
    QMutexLocker lock(&g_mutex);
    closeFile();
    g_dir.clear();
}

void Logger::log(Level level, const QString& module, const QString& text)
{
    const QString message = withoutDirectionMarks(text);  // the title of an action is in the chosen language
    {
        QMutexLocker lock(&g_mutex);
        appendLine(QStringLiteral("%1 %2 [%3] %4")
                       .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), QString::fromLatin1(levelName(level)), module,
                            message));
    }
    if (level >= Level::Warning && ts3().logMessage) {
        const QByteArray line = (module + QStringLiteral(": ") + message).toUtf8();
        ts3().logMessage(line.constData(), level == Level::Error ? LogLevel_ERROR : LogLevel_WARNING, PLUGIN_NAME, 0);
    }
}

}  // namespace doa
