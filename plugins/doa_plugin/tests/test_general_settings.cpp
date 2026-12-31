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

#include "core/general_settings.h"
#include "core/settings_store.h"

#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

class GeneralSettingsTests : public QObject {
    Q_OBJECT
  private slots:
    void defaultsAreImmediateSending()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        const doa::GeneralSettings g = doa::GeneralSettings::load(s);
        QCOMPARE(g.floodProtection, false);
        QCOMPARE(g.floodIntervalMs, 300);
    }

    void roundTrip()
    {
        QTemporaryDir dir;
        {
            doa::SettingsStore s(dir.path());
            doa::GeneralSettings g;
            g.floodProtection = true;
            g.floodIntervalMs = 750;
            g.save(s);
            doa::GeneralSettings::setChannelBanGroup(s, "srvA", 9);
        }
        doa::SettingsStore s(dir.path());
        const doa::GeneralSettings g = doa::GeneralSettings::load(s);
        QCOMPARE(g.floodProtection, true);
        QCOMPARE(g.floodIntervalMs, 750);
        QCOMPARE(doa::GeneralSettings::channelBanGroup(s, "srvA"), uint64(9));
        QCOMPARE(doa::GeneralSettings::channelBanGroup(s, "srvB"), uint64(0));
    }

    void intervalClamped()
    {
        QTemporaryDir dir;
        doa::SettingsStore s(dir.path());
        doa::GeneralSettings g;
        g.floodIntervalMs = 5;
        g.save(s);
        QCOMPARE(doa::GeneralSettings::load(s).floodIntervalMs, 100);
        g.floodIntervalMs = 99999;
        g.save(s);
        QCOMPARE(doa::GeneralSettings::load(s).floodIntervalMs, 5000);
        // also a value that is in the file already (edited by hand, restored)
        for (const auto& [stored, used] : {qMakePair(5, 100), qMakePair(99999, 5000), qMakePair(-1, 100)}) {
            s.setGlobal({{"general", QJsonObject{{"floodIntervalMs", stored}}}});
            QCOMPARE(doa::GeneralSettings::load(s).floodIntervalMs, used);
        }
    }
};
DOA_TEST(GeneralSettingsTests)

#include "test_general_settings.moc"
