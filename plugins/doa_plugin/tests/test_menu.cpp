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

#include "core/menu_manager.h"
#include "logic/i18n.h"
#include "ui/settings_window.h"

#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QScrollBar>
#include <QMainWindow>
#include <QMenuBar>
#include <QSet>
#include <QTimer>
#include <QTreeView>
#include <QTranslator>
#include <QtTest>
#include <memory>
#include <stdexcept>

using doa::MenuItemSpec;
using doa::MenuLayout;

namespace {
QList<MenuItemSpec> sample()
{
    QList<MenuItemSpec> s;
    s.append({PLUGIN_MENU_TYPE_GLOBAL, "Poke All Clients…", "Mass Actions", false, {}});
    s.append({PLUGIN_MENU_TYPE_CHANNEL, "Poke All Clients in Channel…", "", false, {}});
    s.append({PLUGIN_MENU_TYPE_GLOBAL, "General Options…", "", true, {}});
    s.append({PLUGIN_MENU_TYPE_GLOBAL, "Message All Clients…", "Mass Actions", false, {}});
    s.append({PLUGIN_MENU_TYPE_CLIENT, "Add/Remove Server Group by ID…", "", false, {}});
    s.append({PLUGIN_MENU_TYPE_CHANNEL, "Kick Clients from Channel…", "", true, {}});
    return s;
}

QStringList g_printed;
void fakePrint(const char* message) { g_printed << QString::fromUtf8(message); }

// the menu bar's titles; TeamSpeak's own menus are faked by two
QString menus(QMenuBar* bar)
{
    QStringList out;
    for (QAction* a : bar->actions())
        out << a->text();
    return out.join(", ");
}
void fillMenuBar(QMenuBar* bar)
{
    bar->addMenu("Connections");
    bar->addMenu("Help");
}
}  // namespace

class MenuTests : public QObject {
    Q_OBJECT
  private slots:
    void cleanup() { doa::setLanguage("en"); }  // also after a test that failed

    void menuIdsStableAndUnique()
    {
        const MenuLayout a = MenuLayout::build(sample());
        const MenuLayout b = MenuLayout::build(sample());
        QCOMPARE(a.sdkItems.size(), 3);
        QSet<int> ids;
        for (int i = 0; i < a.sdkItems.size(); ++i) {
            QCOMPARE(a.sdkItems[i].id, b.sdkItems[i].id);
            QVERIFY(a.sdkItems[i].id > 0);
            ids.insert(a.sdkItems[i].id);
        }
        QCOMPARE(ids.size(), 3);
        QCOMPARE(a.sdkItems[0].specIndex, 1);
        QCOMPARE(a.sdkItems[2].specIndex, 5);
        QVERIFY(a.sdkItems[2].separatorBefore);
    }

    void itemPlacedAfterAnotherModulesItem()
    {
        // "Move Selected Clients Here" belongs to a later module but is shown among the moves
        QList<MenuItemSpec> s;
        s.append({PLUGIN_MENU_TYPE_CHANNEL, "Move Clients to My Channel…", "", true, {}});
        s.append({PLUGIN_MENU_TYPE_CHANNEL, "Move All Clients from Server Here…", "", false, {}});
        s.append({PLUGIN_MENU_TYPE_CHANNEL, "Kick Clients from Channel…", "", true, {}});
        s.append({PLUGIN_MENU_TYPE_CLIENT, "Move All Clients from Server Here…", "", false, {}});
        s.append({PLUGIN_MENU_TYPE_CHANNEL, "Backup This Channel Now", "", false, {}});
        s.append({PLUGIN_MENU_TYPE_CHANNEL, "Move Selected Clients Here", "", false, {}, "Move All Clients from Server Here…"});
        const MenuLayout l = MenuLayout::build(s);
        QStringList channelItems;
        for (const auto& it : l.sdkItems)
            if (it.type == PLUGIN_MENU_TYPE_CHANNEL)
                channelItems << it.text;
        QCOMPARE(channelItems, (QStringList{"Move Clients to My Channel…", "Move All Clients from Server Here…", "Move Selected Clients Here",
                                            "Kick Clients from Channel…", "Backup This Channel Now"}));
        QCOMPARE(l.sdkItems.at(2).id, 6);  // its id stays (registration order)
        // an anchor that does not exist: stays where it was
        s.last().placeAfter = "No Such Item";
        QCOMPARE(MenuLayout::build(s).sdkItems.last().text, QString("Move Selected Clients Here"));
    }

    void topMenuPathsGrouped()
    {
        const MenuLayout l = MenuLayout::build(sample());
        // root: [submenu "Mass Actions" (2 items)], separator, "General Options…"
        QCOMPARE(l.top.size(), 2);
        QCOMPARE(l.top[0].submenu, QString("Mass Actions"));
        QCOMPARE(l.top[0].children, (QList<int>{0, 3}));
        QCOMPARE(l.top[1].submenu, QString());
        QCOMPARE(l.top[1].children, (QList<int>{2}));
        QVERIFY(l.top[1].separatorBefore);
    }

    void sdkMenuClickRunsAfterTheCallback()
    {
        // TeamSpeak's menu callback must return before a handler runs (a handler may open a modal dialog)
        int runs = 0;
        uint64 gotSch = 0, gotId = 0;
        QList<MenuItemSpec> specs;
        specs.append({PLUGIN_MENU_TYPE_CLIENT, "Do It", "", false, [&](uint64 sch, uint64 id) { ++runs, gotSch = sch, gotId = id; }});
        doa::MenuManager m;
        m.setSpecs(specs);
        m.onSdkMenuItem(3, PLUGIN_MENU_TYPE_CLIENT, 1, 42);
        QCOMPARE(runs, 0);
        QTRY_COMPARE(runs, 1);
        QCOMPARE(gotSch, uint64(3));
        QCOMPARE(gotId, uint64(42));
    }

    void sdkMenuClickOfDisabledModuleDoesNothing()
    {
        Owner owner;
        owner.setDisabledByGuard("boom");
        int runs = 0;
        QList<MenuItemSpec> specs;
        MenuItemSpec s{PLUGIN_MENU_TYPE_CHANNEL, "Do It", "", false, [&](uint64, uint64) { ++runs; }};
        s.owner = &owner;
        specs.append(s);
        doa::MenuManager m;
        m.setSpecs(specs);
        m.onSdkMenuItem(3, PLUGIN_MENU_TYPE_CHANNEL, 1, 7);
        QTest::qWait(30);
        QCOMPARE(runs, 0);
    }

    void sdkMenuHandlerExceptionDisablesItsModule()
    {
        Owner owner;
        QList<MenuItemSpec> specs;
        MenuItemSpec s{PLUGIN_MENU_TYPE_CHANNEL, "Do It", "", false, [](uint64, uint64) { throw std::runtime_error("menu boom"); }};
        s.owner = &owner;
        specs.append(s);
        doa::MenuManager m;
        m.setSpecs(specs);
        m.onSdkMenuItem(3, PLUGIN_MENU_TYPE_CHANNEL, 1, 7);
        QTRY_VERIFY(!owner.enabled());
        QVERIFY(owner.disabledReason().contains("menu boom"));
    }

    void contextMenusAreEnglishWithoutTheTopMenu()
    {
        // TeamSpeak's menu bar is not there (yet, or never): the menus of DOA's own windows are English all the same
        const QList<QTimer*> before = doa::runtimeParent()->findChildren<QTimer*>();
        {
            doa::MenuManager m;
            m.installTopMenu();
            for (QTimer* t : doa::runtimeParent()->findChildren<QTimer*>())
                if (!before.contains(t))
                    delete t;  // its next try to find the menu bar
            QWidget window;
            window.setObjectName("doa_settings");
            QScrollBar bar(Qt::Vertical, &window);
            class Turkish : public QTranslator {
              public:
                bool isEmpty() const override { return false; }
                QString translate(const char* context, const char* source, const char* = nullptr, int = -1) const override
                {
                    return QLatin1String(context) == QLatin1String("QScrollBar") && QLatin1String(source) == QLatin1String("Top") ? QString("En ust") : QString();
                }
            } turkish;
            qApp->installTranslator(&turkish);
            QMenu menu(&bar);
            QAction* top = menu.addAction(QScrollBar::tr("Top"));
            const QString translated = top->text();
            menu.popup(QPoint(0, 0));
            const QString shown = top->text();
            menu.close();
            qApp->removeTranslator(&turkish);
            QCOMPARE(translated, QString("En ust"));
            QCOMPARE(shown, QString("Top"));
            m.uninstall();
        }
    }

    void topMenuComesWhenTheWindowOpensLate()
    {
        // TeamSpeak started into the tray: its main window may open long after the plugin was loaded
        QMainWindow window;
        fillMenuBar(window.menuBar());
        doa::MenuManager m;
        m.setSpecs(sample());
        m.setInstallTiming(5, 3, 10);
        m.installTopMenu();
        QTest::qWait(100);  // all the quick tries are over
        QCOMPARE(menus(window.menuBar()), QString("Connections, Help"));
        window.show();
        QTRY_COMPARE_WITH_TIMEOUT(menus(window.menuBar()), QString("Connections, DOA Plugin, Help"), 2000);
        // replaced while the window is hidden (and shown again later): installed in the new one
        window.hide();
        auto* bar = new QMenuBar;
        fillMenuBar(bar);
        window.setMenuBar(bar);
        QTest::qWait(100);
        window.show();
        QTRY_COMPARE_WITH_TIMEOUT(menus(bar), QString("Connections, DOA Plugin, Help"), 2000);
        m.uninstall();
        QCOMPARE(menus(bar), QString("Connections, Help"));
        QTest::qWait(50);  // nothing installs it again after the plugin stopped
        QCOMPARE(menus(bar), QString("Connections, Help"));
    }

    void otherMainWindowsAreLeftAlone()
    {
        // another plugin may have a main window of its own: TeamSpeak's is the one with the server tree
        const auto check = [](bool foreignFirst) {
            std::unique_ptr<QMainWindow> foreign, window;
            if (foreignFirst)
                foreign = std::make_unique<QMainWindow>();
            window = std::make_unique<QMainWindow>();
            if (!foreign)
                foreign = std::make_unique<QMainWindow>();
            auto* tree = new QTreeView(window.get());
            tree->setObjectName("ServerTreeView");
            window->setCentralWidget(tree);
            fillMenuBar(window->menuBar());
            window->show();
            foreign->show();
            QCOMPARE(doa::mainWindowWidget(), static_cast<QWidget*>(window.get()));
            doa::MenuManager m;
            m.setSpecs(sample());
            m.setInstallTiming(5, 3, 10);
            m.installTopMenu();
            QTRY_COMPARE_WITH_TIMEOUT(menus(window->menuBar()), QString("Connections, DOA Plugin, Help"), 1000);
            QVERIFY(!foreign->findChild<QMenuBar*>());
            QTest::qWait(30);  // the watchdog looks at the same window
            QVERIFY(!foreign->findChild<QMenuBar*>());
            m.uninstall();
        };
        check(true);
        check(false);
    }

    void hotkeyOfDisabledModuleSaysSo()
    {
        TS3Functions f{};
        f.printMessageToCurrentTab = fakePrint;
        doa::Plugin::instance().setFunctions(f);
        g_printed.clear();
        Owner owner, other;
        doa::HotkeySpec h{"doa_poke_all", "DOA Plugin: Poke All Clients"}, o{"doa_other", "Other"};
        h.owner = &owner;
        o.owner = &other;
        doa::MenuManager m;
        m.setHotkeys({h, o});
        QVERIFY(!m.hotkeyUnavailable("doa_poke_all"));
        owner.setDisabledByGuard("boom");
        QVERIFY(m.hotkeyUnavailable("doa_poke_all"));  // like the same item in a menu
        QVERIFY(!m.hotkeyUnavailable("doa_other"));
        QVERIFY(!m.hotkeyUnavailable("unknown"));
        doa::setLanguage("fr");  // a no-break space before the colon
        QVERIFY(m.hotkeyUnavailable("doa_poke_all"));
        doa::setLanguage("ja");  // a full-width colon
        QVERIFY(m.hotkeyUnavailable("doa_poke_all"));
        QVERIFY(!g_printed.last().contains(doa::i18n("DOA Plugin: Poke All Clients")));
        QVERIFY(!g_printed.at(1).contains(QString::fromUtf8("DOA Plugin\u00a0:")));
        doa::setLanguage("en");
        doa::Plugin::instance().setFunctions(TS3Functions{});
        QCOMPARE(g_printed.size(), 3);
        QVERIFY2(g_printed.first().contains("\"Poke All Clients\" is unavailable: module 'owner'"), qPrintable(g_printed.first()));
    }

  private:
    class Owner : public doa::Module {
      public:
        QString id() const override { return QStringLiteral("owner"); }
    };
};
DOA_TEST(MenuTests)

#include "test_menu.moc"
