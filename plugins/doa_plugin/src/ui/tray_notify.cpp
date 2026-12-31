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
#include "ui/tray_notify.h"

#include "core/action_queue.h"
#include "core/logger.h"
#include "core/plugin.h"

#include <QApplication>
#include <QDir>
#include <QPointer>
#include <QSystemTrayIcon>
#include <QWidget>

namespace doa {

namespace {
QPointer<QSystemTrayIcon> g_own;

QSystemTrayIcon* teamSpeakTrayIcon()
{
    for (QSystemTrayIcon* t : qApp->findChildren<QSystemTrayIcon*>())
        if (t->isVisible() && t != g_own)
            return t;
    for (QWidget* w : QApplication::topLevelWidgets())
        for (QSystemTrayIcon* t : w->findChildren<QSystemTrayIcon*>())
            if (t->isVisible() && t != g_own)
                return t;
    return nullptr;
}
}  // namespace

bool teamSpeakTrayIconVisible() { return qApp && teamSpeakTrayIcon() != nullptr; }

void showTrayMessage(const QString& title, const QString& text)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    QSystemTrayIcon* icon = teamSpeakTrayIcon();
    logInfo(QStringLiteral("tray"), icon ? QStringLiteral("Windows notification via the TeamSpeak tray icon") : QStringLiteral("Windows notification via the DOA tray icon"));
    if (!icon) {
        if (!g_own) {
            g_own = new QSystemTrayIcon(qApp->windowIcon(), runtimeParent());
            g_own->setToolTip(QStringLiteral("DOA Plugin"));
        }
        g_own->show();
        icon = g_own;
        // Hide our own icon again once the last notification is gone (one timer, restarted by every message; it is
        // never deleted on its own, so a restart cannot hit a timer that is about to go).
        static QPointer<QTimer> hideTimer;
        if (!hideTimer) {
            hideTimer = new QTimer(runtimeParent());
            hideTimer->setSingleShot(true);
            QObject::connect(hideTimer, &QTimer::timeout, hideTimer, [] {
                if (g_own)
                    g_own->hide();
            });
        }
        hideTimer->start(12000);
    }
    icon->showMessage(title, text, QSystemTrayIcon::Information, 8000);
}

}  // namespace doa

namespace doa {

void playSoundFile(uint64 sch, const QString& path)
{
    if (!ts3().playWaveFile)
        return;
    // TeamSpeak takes UTF-8 paths (the user folder may hold spaces and non-ASCII letters)
    if (const unsigned e = ts3().playWaveFile(sch, QDir::toNativeSeparators(path).toUtf8().constData()); e != ERROR_ok)
        logWarning(QStringLiteral("notify"), QStringLiteral("Could not play %1: %2").arg(QDir::toNativeSeparators(path), errorText(e)));
}

void playTeamSpeakSound(uint64 sch, const QString& file)
{
    if (!ts3().getResourcesPath)
        return;
    char buf[1024] = {};
    ts3().getResourcesPath(buf, sizeof buf);
    playSoundFile(sch, QDir(QString::fromUtf8(buf)).filePath(QStringLiteral("sound/default/") + file));
}

}  // namespace doa
