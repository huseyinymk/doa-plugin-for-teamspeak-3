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
#include "core/commands.h"

#include "core/logger.h"
#include "logic/i18n.h"
#include "plugin_info.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMainWindow>
#include <QTextStream>
#include <QWidget>

namespace doa {
namespace {

void dumpTree(QObject* o, int depth, QTextStream& ts)
{
    if (depth > 16)
        return;
    QString extra;
    if (auto* w = qobject_cast<QWidget*>(o))
        extra = QStringLiteral(" visible=%1 %2x%3").arg(w->isVisible()).arg(w->width()).arg(w->height());
    ts << QString(depth * 2, ' ') << o->metaObject()->className() << " '" << o->objectName() << "'" << extra << '\n';
    for (QObject* c : o->children())
        dumpTree(c, depth + 1, ts);
}

}  // namespace

bool Commands::handle(uint64 sch, const QString& command)
{
    QStringList args = command.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QString sub = args.isEmpty() ? QString() : args.first().toLower();
    if (!args.isEmpty())
        args.first() = sub;
    if (sub == QLatin1String("version")) {
        out_(QStringLiteral("%1 v%2 (Plugin API %3)").arg(QStringLiteral(PLUGIN_NAME), QStringLiteral(PLUGIN_VERSION)).arg(PLUGIN_API_VERSION));
    } else if (sub == QLatin1String("cancel")) {
        if (cancel_)
            cancel_();
    } else if (sub == QLatin1String("diag")) {
        diag();
    } else if (sub.isEmpty() || sub == QLatin1String("help") || !fallback_ || !fallback_(sch, args)) {
        help();
    }
    return true;
}

void Commands::help()
{
    out_(i18n("DOA Plugin commands: /doa help | /doa version | /doa cancel (stop running action) | /doa theme <name> (change the theme) | "
              "/doa diag (write diagnostics)"));
}

void Commands::diag()
{
    const QString dir = QDir(Logger::directory()).filePath(QStringLiteral("../diag"));
    QDir().mkpath(dir);
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QFile f(QDir(dir).filePath(QStringLiteral("tree-%1.txt").arg(stamp)));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        out_(i18n("Could not write %1: %2").arg(QDir::toNativeSeparators(QDir::cleanPath(f.fileName())), f.errorString()));
        return;
    }
    QTextStream ts(&f);
    ts.setCodec("UTF-8");
    for (QWidget* w : QApplication::topLevelWidgets())
        dumpTree(w, 0, ts);
    for (QWidget* w : QApplication::topLevelWidgets())
        if (qobject_cast<QMainWindow*>(w))
            w->grab().save(QDir(dir).filePath(QStringLiteral("main-%1.png").arg(stamp)));
    out_(i18n("Diagnostics written to %1").arg(QDir::toNativeSeparators(QDir::cleanPath(dir))));
}

}  // namespace doa
