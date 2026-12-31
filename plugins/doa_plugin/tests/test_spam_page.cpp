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

#include "core/hub.h"
#include "ui/spam_blocker_page.h"

#include <QTreeWidget>
#include <QtTest>

using namespace doa;

class SpamPageTests : public QObject {
    Q_OBJECT
  private slots:
    void blockedListRefreshIsCoalesced()
    {
        // every blocked message used to rebuild the list inside TeamSpeak's message callback; a flood now costs one
        // rebuild per 100 ms, after the callback
        SpamBlockerPage page;
        auto* list = page.findChild<QTreeWidget*>("blocked");
        QVERIFY(list);
        new QTreeWidgetItem(list, {"marker"});
        for (int i = 0; i < 30; ++i)
            emit Hub::instance().spamBlocked();
        QCOMPARE(list->topLevelItemCount(), 1);  // not rebuilt inside the callback
        QTRY_COMPARE_WITH_TIMEOUT(list->topLevelItemCount(), 0, 1000);  // rebuilt once, from the (empty) list
    }
};
DOA_TEST(SpamPageTests)

#include "test_spam_page.moc"
