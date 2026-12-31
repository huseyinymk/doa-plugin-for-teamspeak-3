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
#include "core/server_state.h"

#include <QApplication>
#include <QWidget>
#include <QtTest>
#include <cstdlib>
#include <cstring>

using namespace doa;

// The test classes share one process and DOA's singletons. The runner (test_main.cpp) stops the plugin after every
// class, so nothing a class left behind reaches the next one: these two classes run one after the other.
namespace {
bool g_lateCall = false;

unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}
unsigned fakeServerString(uint64, size_t, char** out)
{
    *out = static_cast<char*>(std::malloc(5));
    std::memcpy(*out, "Left", 5);
    return ERROR_ok;
}
}  // namespace

class LeavesThingsBehindTests : public QObject {
    Q_OBJECT
  private slots:
    void leavesAWindowATimerAndAServer()
    {
        TS3Functions f{};
        f.freeMemory = fakeFree;
        f.getServerVariableAsString = fakeServerString;
        Plugin::instance().setFunctions(f);
        QCOMPARE(Plugin::instance().state().serverUid(1), QString("Left"));  // kept for the tab
        auto* window = new QWidget;
        window->setObjectName(QStringLiteral("doa_left_behind"));
        window->show();
        g_lateCall = false;
        after(50, [] { g_lateCall = true; });
    }
};
DOA_TEST(LeavesThingsBehindTests)

class StartsCleanTests : public QObject {
    Q_OBJECT
  private slots:
    void nothingIsLeftOfTheClassBefore()
    {
        QVERIFY(!ts3().getServerVariableAsString);
        QVERIFY(Plugin::instance().state().serverUid(1).isEmpty());
        for (QWidget* w : QApplication::topLevelWidgets())
            QVERIFY2(!w->objectName().startsWith(QLatin1String("doa_")), qPrintable(w->objectName()));
        QTest::qWait(100);
        QVERIFY(!g_lateCall);
    }
};
DOA_TEST(StartsCleanTests)
#include "test_isolation.moc"
