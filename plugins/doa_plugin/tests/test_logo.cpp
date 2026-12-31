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
#include "ui/logo.h"
#include "plugin_info.h"

#include <QApplication>
#include <QImage>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QtTest>

// A row of TeamSpeak's Options > Addons > Plugins (found by its class name).
namespace com::teamspeak::ui::addons {
class Addon_Frame : public QWidget {
    Q_OBJECT
  public:
    explicit Addon_Frame(const QString& title) : name(new QLabel(title, this)), about(new QLabel("What it does, in one long line of text.", this)), button(new QPushButton("Enabled", this))
    {
        name->setGeometry(12, 12, 600, 20);
        about->setGeometry(12, 120, 600, 20);
    }
    void resizeEvent(QResizeEvent*) override { button->setGeometry(width() - 120, 30, 100, 30); }
    QLabel* logo() const { return findChild<QLabel*>("doa_logo"); }
    QLabel *name, *about;
    QPushButton* button;
};
}  // namespace com::teamspeak::ui::addons
using com::teamspeak::ui::addons::Addon_Frame;

namespace {
bool isOrange(QColor c) { return c.alpha() > 200 && c.red() > 200 && c.green() > 60 && c.green() < 140 && c.blue() < 60; }
bool isBlue(QColor c) { return c.alpha() > 200 && c.blue() > 170 && c.red() < 90; }
}  // namespace

class LogoTests : public QObject {
    Q_OBJECT
    doa::MenuManager menus_;  // its application event filter places the logo
  private slots:
    void initTestCase() { menus_.installTopMenu(); }
    void cleanupTestCase() { menus_.uninstall(); }

    void theLampIsInTheBubble()
    {
        const QImage logo = doa::logoPixmap(128).toImage();
        QVERIFY(isOrange(logo.pixelColor(70, 64)));
        QVERIFY(isBlue(logo.pixelColor(31, 64)));  // the D's stem
        QCOMPARE(logo.pixelColor(94, 64).alpha(), 0);  // between the lamp and the bowl
        QCOMPARE(logo.pixelColor(2, 2).alpha(), 0);
        QVERIFY(isOrange(doa::logoPixmap(16).toImage().pixelColor(8, 8)));  // still there at menu size
    }

    void doaWindowsCarryTheLogo()
    {
        QWidget ours, theirs;
        ours.setObjectName("doa_settings");
        theirs.setObjectName("OptionsDialog");
        ours.show();
        theirs.show();
        QCOMPARE(ours.windowIcon().cacheKey(), doa::logoIcon().cacheKey());
        QVERIFY(theirs.windowIcon().cacheKey() != doa::logoIcon().cacheKey());
    }

    void theContextMenuEntryHasTheLogoAndTheShortName()
    {
        QMenu context;
        QAction* other = context.addMenu("Other Plugin")->menuAction();
        QAction* ours = context.addMenu("&" PLUGIN_NAME)->menuAction();
        context.popup(QPoint(0, 0));
        QVERIFY(!ours->icon().isNull());
        QVERIFY(other->icon().isNull());
        QCOMPARE(ours->text(), QString("DOA Plugin"));  // short, as the texts name it ("DOA Plugin > Tools > ...")
        QCOMPARE(other->text(), QString("Other Plugin"));
        context.close();
    }

    void ourAddonRowShowsTheLogo()
    {
        Addon_Frame ours("<b>" PLUGIN_NAME "</b>"), other("<b>ClientQuery</b>");
        for (Addon_Frame* f : {&ours, &other}) {
            f->resize(900, 160);
            f->show();
        }
        QTRY_VERIFY(ours.logo() && ours.logo()->isVisible());
        QVERIFY(!ours.logo()->pixmap(Qt::ReturnByValue).isNull());
        QTest::qWait(20);
        QVERIFY(!other.logo());
        const QRect at = ours.logo()->geometry();
        QVERIFY(at.right() < ours.button->x() && at.top() >= 0 && at.bottom() <= ours.height());

        ours.resize(1200, 160);  // it keeps its place beside the buttons
        QTRY_COMPARE(ours.button->x() - ours.logo()->geometry().right(), 900 - 120 - at.right());
        QCOMPARE(ours.findChildren<QLabel*>("doa_logo").size(), 1);
    }

    void theLogoNeverCoversTheRowsText()
    {
        Addon_Frame row("<b>" PLUGIN_NAME "</b>");
        row.resize(900, 160);
        row.show();
        QTRY_VERIFY(row.logo() && row.logo()->isVisible());
        row.resize(row.name->sizeHint().width() + 150, 160);  // only the name and the button fit
        QTRY_VERIFY(!row.logo()->isVisible());
    }

    void theLogoStandsStill()  // nothing in the plugin moves by itself: it would keep the processor busy
    {
        Addon_Frame row("<b>" PLUGIN_NAME "</b>");
        row.resize(900, 160);
        row.show();
        QTRY_VERIFY(row.logo() && row.logo()->isVisible());
        const qint64 picture = row.logo()->pixmap(Qt::ReturnByValue).cacheKey();
        QTest::qWait(1000);
        QCOMPARE(row.logo()->pixmap(Qt::ReturnByValue).cacheKey(), picture);
    }

    void theLogoIsBackAfterAReloadWithTheListOpen()
    {
        // Reload is a button of this very list: the row is on screen already when the plugin starts again
        menus_.uninstall();
        Addon_Frame row("<b>" PLUGIN_NAME "</b>");
        row.resize(900, 160);
        row.show();
        QTest::qWait(20);
        QVERIFY(!row.logo());
        menus_.installTopMenu();
        QTRY_VERIFY(row.logo() && row.logo()->isVisible());
    }

    void nothingOfOursIsLeftAfterShutdown()
    {
        Addon_Frame row("<b>" PLUGIN_NAME "</b>");
        row.resize(900, 160);
        row.show();
        QTRY_VERIFY(row.logo());
        doa::removeLogos();
        QVERIFY(!row.logo());
    }
};
DOA_TEST(LogoTests)
#include "test_logo.moc"
