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
#include "test_registry.h"

#include "core/plugin.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <cstdio>
#include <random>

// QtTest's stdout logger shows nothing in this program, so each class writes its results
// to a file which is then echoed. Exit code = number of failed classes.
//
// doa_tests [class name…] [QtTest options]: only these classes (all without a name).
// DOA_TEST_PART=<n>/<of>: every <of>-th class, from the <n>-th on (parts for a parallel run).
// DOA_TEST_SHUFFLE=<number>: the classes in another order (the same number gives the same order again).
int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    // No test asks the real servers: without a FakeWeb the questions go to an address that nothing is sent to.
    app.setProperty("doa_links_url", QStringLiteral("none:"));
    app.setProperty("doa_updates_url", QStringLiteral("none:"));
    // The QSQLITE driver of the Qt SDK in third_party (TeamSpeak has its own copy next to its executable).
    for (QDir d(QCoreApplication::applicationDirPath()); !d.isRoot(); d.cdUp()) {
        const QString plugins = d.filePath(QStringLiteral("third_party/qt5/5.15.2/msvc2019_64/plugins"));
        if (QDir(plugins).exists()) {
            QCoreApplication::addLibraryPath(plugins);
            break;
        }
    }
    // The offscreen test platform has no system fonts: load Windows' icon font like the real platform has it. Before the
    // first class, because the plugin looks for it only once.
    for (const char* f : {"C:/Windows/Fonts/SegoeIcons.ttf", "C:/Windows/Fonts/segmdl2.ttf"})
        QFontDatabase::addApplicationFont(QLatin1String(f));
    auto tests = doatest::registry();
    std::printf("doa_tests: %zu test classes registered\n", tests.size());

    QStringList options;
    QList<QByteArray> only;
    for (int i = 1; i < argc; ++i) {
        const bool isClass = std::any_of(tests.cbegin(), tests.cend(), [&](const doatest::Test& t) { return qstrcmp(t.name, argv[i]) == 0; });
        if (isClass)
            only << QByteArray(argv[i]);
        else
            options << QString::fromLocal8Bit(argv[i]);
    }
    if (!only.isEmpty())
        tests.erase(std::remove_if(tests.begin(), tests.end(), [&](const doatest::Test& t) { return !only.contains(t.name); }), tests.end());
    if (const QStringList part = qEnvironmentVariable("DOA_TEST_PART").split(QLatin1Char('/')); part.size() == 2) {
        const int n = part.at(0).toInt(), of = part.at(1).toInt();
        if (n < 1 || of < n)
            return 2;
        decltype(tests) mine;
        for (size_t i = static_cast<size_t>(n - 1); i < tests.size(); i += static_cast<size_t>(of))
            mine.push_back(tests.at(i));
        tests = std::move(mine);
    }
    if (tests.empty())
        return 2;  // a run without tests must not pass
    if (const int seed = qEnvironmentVariableIntValue("DOA_TEST_SHUFFLE")) {
        std::shuffle(tests.begin(), tests.end(), std::mt19937(static_cast<unsigned>(seed)));
        std::printf("doa_tests: shuffled with %d\n", seed);
    }

    QTemporaryDir tmp;
    if (!tmp.isValid()) {
        std::printf("doa_tests: no temporary folder (%s)\n", tmp.errorString().toUtf8().constData());
        return 3;
    }
    int failed = 0;
    int index = 0;
    for (const doatest::Test& test : tests) {
        std::printf("doa_tests: %s\n", test.name);
        std::fflush(stdout);  // a crash inside the class still leaves its name and every result before it
        auto obj = test.make();
        const QString out = tmp.filePath(QStringLiteral("result-%1.txt").arg(index++));
        const QStringList args = QStringList{QString::fromLocal8Bit(argv[0]), QStringLiteral("-o"), out + QStringLiteral(",txt")} + options;
        const int rc = QTest::qExec(obj.get(), args);
        QFile f(out);
        if (f.open(QIODevice::ReadOnly)) {
            const QByteArray text = f.readAll();
            std::fwrite(text.constData(), 1, static_cast<size_t>(text.size()), stdout);
        }
        if (rc != 0)
            ++failed;
        // The classes share DOA's singletons: what this one left (faked TeamSpeak functions, open windows, timers and
        // queued calls, a tab's cached server) must not reach the next one.
        obj.reset();
        doa::Plugin::instance().setFunctions(TS3Functions{});
        doa::Plugin::instance().shutdown();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }
    std::printf("doa_tests: %d of %zu test classes failed\n", failed, tests.size());
    std::fflush(stdout);
    return failed;
}
