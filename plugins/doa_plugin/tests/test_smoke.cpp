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

#include "plugin_info.h"

#include <QRegularExpression>
#include <QtTest>

class Smoke : public QObject {
    Q_OBJECT
  private slots:
    // from CMake; its value is not repeated here (that only had to be changed with every release)
    void versionIsSet() { QVERIFY(QRegularExpression("^[0-9]+\\.[0-9]+\\.[0-9]+$").match(PLUGIN_VERSION).hasMatch()); }
};
DOA_TEST(Smoke)

#include "test_smoke.moc"
