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
#include "cpu_time.h"
#include "test_registry.h"

#include "logic/bans/ban_logic.h"
#include "logic/punish_logic.h"
#include "logic/themes/palette.h"

#include <QJsonObject>
#include <QtTest>

using namespace doa;

// Broken input that must not hang, and lookups that must stay fast.
class LogicGuardTests : public QObject {
    Q_OBJECT
  private slots:
    void deletableChannelsSurvivesAParentLoop()
    {
        // corrupted channel state: the default channel's parents form a loop (1 -> 2 -> 1); must return, not hang
        const QList<ChannelNode> ch{{1, 2, true}, {2, 1, false}, {3, 0, false}};
        QCOMPARE(deletableChannels(ch), QList<uint64>{3});
    }

    void importFindsDuplicatesInLargeLists()
    {
        QList<BanEntry> existing;
        QJsonArray in;
        for (int i = 0; i < 4000; ++i) {
            BanEntry b;
            b.uid = QStringLiteral("U%1=").arg(i);
            b.reason = QStringLiteral("old");
            existing << b;
            in.append(QJsonObject{{"uid", QStringLiteral("U%1=").arg(i + 2000)}, {"reason", "new"}, {"expires", 0}});
        }
        in.append(QJsonObject{{"uid", "U5000="}, {"expires", 0}});  // twice in the file itself
        in.append(QJsonObject{{"ip", "1.2.3.4"}, {"uid", "U5000="}, {"expires", 0}});  // another ban: ip differs
        const qint64 before = doatest::cpuMs();
        const ImportPlan p = planImport(in, existing, 1000);
        const qint64 took = doatest::cpuMs() - before;
        QVERIFY2(took < 2000, qPrintable(QString::number(took)));  // 4000 x 4000 scans took seconds
        QCOMPARE(p.duplicates, 2000 + 1);  // U2000..U3999 exist; U5000 once more in the file
        QCOMPARE(p.add.size(), 2000 + 1);
        QCOMPARE(p.add.last().ip, QStringLiteral("1.2.3.4"));
    }

    void cachedBasePalettesMatchTheBuiltOnes()
    {
        for (const QString& base : {QStringLiteral("dark"), QStringLiteral("black"), QStringLiteral("light")}) {
            ThemePreset p;
            p.base = base;
            const QHash<QString, QColor> built = basePalette(base == "dark" ? PaletteBase::Dark : base == "black" ? PaletteBase::Black : PaletteBase::Light);
            QVERIFY(!built.isEmpty());
            QCOMPARE(presetPalette(p), built);
            for (auto it = built.cbegin(); it != built.cend(); ++it)
                QCOMPARE(presetColor(p, it.key()), it.value());
            // editing still stores only real differences
            setPresetColor(p, built.cbegin().key(), built.cbegin().value());
            QVERIFY(p.colors.isEmpty());
        }
    }
};
DOA_TEST(LogicGuardTests)
#include "test_logic_guards.moc"
