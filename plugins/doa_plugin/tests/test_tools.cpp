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

#include "logic/tools/multi_select.h"
#include "logic/tools/uid.h"

#include <QtTest>

using namespace doa;

class ToolsTests : public QObject {
    Q_OBJECT
  private slots:
    void uidValidation()
    {
        QVERIFY(isValidUid(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLTE=")));
        QVERIFY(isValidUid(QStringLiteral("  RE9BLVBsdWdpbi1leGFtcGxlLTE=  ")));
        QVERIFY(isValidUid(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLTI=")));
        QVERIFY(!isValidUid(QString()));
        QVERIFY(!isValidUid(QStringLiteral("abc")));
        QVERIFY(!isValidUid(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLT!=")));
        QVERIFY(!isValidUid(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLTEA")));  // no padding
    }

    void selectionMappingSkipsMismatch()
    {
        // tree rows: type 0 server, 1 channel, 2 client (role 256), id (257), name (258)
        const QList<SelectedRow> rows{{2, 5, "Bot1"}, {1, 3, "Room"}, {2, 7, "Me"}, {2, 9, "Gone"}, {2, 5, "Bot1"}, {2, 8, "Bot3"}};
        const QHash<anyID, KnownClient> known{{5, {"Bot1", "B1="}}, {6, {"Bot2", "B2="}}, {7, {"Me", "ME="}}, {8, {"Bot3", "B3="}}};
        // channels, me, clients that left and duplicates are skipped
        const SelectionMap ok = mapSelection(rows, known, 7);
        QCOMPARE(ok.ids, (QList<anyID>{5, 8}));
        QVERIFY(ok.mismatched.isEmpty());
        QVERIFY(!selectionUntrusted(ok));
        // one client renamed at the wrong moment: only that row is left out, the feature stays on
        const QList<SelectedRow> renamed{{2, 5, "Bot1"}, {2, 6, "Old Name"}};
        const SelectionMap one = mapSelection(renamed, known, 7);
        QCOMPARE(one.ids, QList<anyID>{5});
        QCOMPARE(one.mismatched, QStringList{"Old Name"});
        QVERIFY(!selectionUntrusted(one));
        // a single selected row that does not match: skipped, not a broken tree
        QVERIFY(!selectionUntrusted(mapSelection({{2, 6, "Old Name"}}, known, 7)));
        // several rows and none matches: the tree's roles cannot be trusted
        const SelectionMap bad = mapSelection({{2, 5, "X"}, {2, 6, "Y"}}, known, 7);
        QVERIFY(bad.ids.isEmpty());
        QVERIFY(selectionUntrusted(bad));
    }

    void selectionNamesReadAgainAtClickTime()
    {
        // captured at the right click as "Bot2 old"; the tree shows the new name when the menu item is clicked
        const QList<SelectedRow> captured{{2, 6, "Bot2 old"}, {2, 9, "Gone"}, {1, 6, "Room"}};
        const QList<SelectedRow> now = withCurrentNames(captured, {{6, "Bot2"}});
        QCOMPARE(now.at(0).name, QString("Bot2"));
        QCOMPARE(now.at(1).name, QString("Gone"));  // not in the tree any more: unchanged
        QCOMPARE(now.at(2).name, QString("Room"));  // channel rows untouched
        QCOMPARE(mapSelection(now, {{6, {"Bot2", "B2="}}}, 7).ids, QList<anyID>{6});
    }

    void selectionSkipsANewcomerWithTheSameId()
    {
        // Alice (id 5) was selected and left; Bob joined with id 5 before the menu click: the tree shows his name for
        // that id now, so the names match, but he was never selected
        const QList<SelectedRow> captured{{2, 5, "Alice", "ALICE="}, {2, 8, "Carl", "CARL="}};
        const QHash<anyID, KnownClient> now{{5, {"Bob", "BOB="}}, {8, {"Carl", "CARL="}}};
        const SelectionMap m = mapSelection(withCurrentNames(captured, {{5, "Bob"}, {8, "Carl"}}), now, 7);
        QCOMPARE(m.ids, QList<anyID>{8});
        QVERIFY(m.mismatched.isEmpty());  // gone, like any client that left
        // only newcomers: not a broken tree either
        const QList<SelectedRow> two{{2, 5, "Alice", "ALICE="}, {2, 8, "Dora", "DORA="}};
        const SelectionMap none = mapSelection(withCurrentNames(two, {{5, "Bob"}, {8, "Carl"}}), now, 7);
        QVERIFY(none.ids.isEmpty());
        QVERIFY(!selectionUntrusted(none));
    }
};
DOA_TEST(ToolsTests)
#include "test_tools.moc"
