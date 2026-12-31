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

#include "fake_tabs.h"
#include "ui/find_client_window.h"
#include "ui/server_tabs.h"

#include <QApplication>
#include <QLineEdit>
#include <QMainWindow>
#include <QPointer>
#include <QTabWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QtTest>

using namespace doa;

// TeamSpeak's tab widget for the servers (found by its class name): the current connection follows the tab a moment
// later, from the event loop.
class ServerViewManager : public QTabWidget {
    Q_OBJECT
  public:
    ServerViewManager(QWidget* parent, const QList<uint64>& tabs) : QTabWidget(parent)
    {
        for (int i = 0; i < tabs.size(); ++i)
            addTab(new QWidget, QString::number(i));
        connect(this, &QTabWidget::currentChanged, this, [tabs](int i) { faketabs::g_current = tabs.at(i); }, Qt::QueuedConnection);
    }
};

class ServerTabsTests : public QObject {
    Q_OBJECT
  private slots:
    void nothingRunsUnderTheCaller()
    {
        // Find Client's own search timer was due while it switched tabs: its result list was replaced under it (crash).
        // Nothing may run before the call returned.
        faketabs::Scene scene;
        for (uint64 sch : {1, 2, 3})
            scene.addTab(sch);
        QMainWindow mw;
        auto* tabs = new ServerViewManager(&mw, {1, 2, 3});
        mw.setCentralWidget(tabs);
        bool ran = false;
        int found = -1;
        QTimer::singleShot(0, &mw, [&] { ran = true; });
        activateServerTab(3, &mw, [&](bool ok) { found = ok; });
        QVERIFY(!ran);
        QCOMPARE(found, -1);
        QTRY_COMPARE(found, 1);
        QCOMPARE(tabs->currentIndex(), 2);
        QCOMPARE(faketabs::g_current, uint64(3));
        // in front already: still answered later, never inside the call
        found = -1;
        activateServerTab(3, &mw, [&](bool ok) { found = ok; });
        QCOMPARE(found, -1);
        QTRY_COMPARE(found, 1);
    }

    void unknownTabGoesBack()
    {
        faketabs::Scene scene;
        for (uint64 sch : {1, 2})
            scene.addTab(sch);
        QMainWindow mw;
        auto* tabs = new ServerViewManager(&mw, {1, 2});
        mw.setCentralWidget(tabs);
        tabs->setCurrentIndex(1);
        QTRY_COMPARE(faketabs::g_current, uint64(2));
        int found = -1;
        activateServerTab(77, &mw, [&](bool ok) { found = ok; });
        QTRY_COMPARE(found, 0);
        QCOMPARE(tabs->currentIndex(), 1);
    }

    void newestSearchWinsAndAClosedWindowGetsNoAnswer()
    {
        faketabs::Scene scene;
        for (uint64 sch : {1, 2, 3})
            scene.addTab(sch);
        QMainWindow mw;
        auto* tabs = new ServerViewManager(&mw, {1, 2, 3});
        mw.setCentralWidget(tabs);
        int first = -1, second = -1;
        activateServerTab(3, &mw, [&](bool ok) { first = ok; });
        auto* window = new QObject;
        activateServerTab(2, window, [&](bool ok) { second = ok; });
        delete window;
        QTRY_COMPARE(tabs->currentIndex(), 1);
        QTest::qWait(100);
        QCOMPARE(tabs->currentIndex(), 1);
        QCOMPARE(first, -1);
        QCOMPARE(second, -1);
    }

    void findClientGoesToTheConnectionChosen()
    {
        // the same person is connected twice (PC and phone): a double click goes to the one on that row
        faketabs::Scene scene;
        faketabs::FakeTab& tab = scene.addTab(1);
        tab.channels.insert(30, {QStringLiteral("Garden")});
        tab.clients.insert(5, {QStringLiteral("Ali"), QStringLiteral("U="), 30});
        tab.clients.insert(6, {QStringLiteral("Ali (phone)"), QStringLiteral("U="), 20});
        FindClientWindow::open();
        QPointer<QWidget> w;
        for (QWidget* t : QApplication::topLevelWidgets())
            if (t->objectName() == QLatin1String("doa_find_client"))
                w = t;
        QVERIFY(w);
        w->findChild<QLineEdit*>(QStringLiteral("query"))->setText(QStringLiteral("ali"));
        auto* tree = w->findChild<QTreeWidget*>(QStringLiteral("results"));
        QTRY_COMPARE(tree->topLevelItemCount(), 2);
        QCOMPARE(tree->topLevelItem(0)->childCount(), 2);
        for (int row : {0, 1}) {
            QTreeWidgetItem* it = tree->topLevelItem(0)->child(row);
            faketabs::g_moves.clear();
            tree->setCurrentItem(it);
            QTest::keyClick(tree, Qt::Key_Return);  // (a double click activates the row too)
            QTRY_COMPARE(faketabs::g_moves, QList<uint64>{it->text(0) == QLatin1String("Ali") ? uint64(30) : uint64(20)});
        }
        // renamed since the search: still found by their identity
        tab.clients.remove(6);
        tab.clients[5].nick = QStringLiteral("Veli");
        faketabs::g_moves.clear();
        emit tree->itemActivated(tree->topLevelItem(0)->child(0), 0);
        QTRY_COMPARE(faketabs::g_moves, QList<uint64>{30});
        w->close();
        QTRY_VERIFY(!w);
    }
};
DOA_TEST(ServerTabsTests)
#include "test_server_tabs.moc"
