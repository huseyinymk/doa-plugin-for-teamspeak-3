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
#include "ui/settings_window.h"

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QWheelEvent>
#include <QtTest>

using namespace doa;

namespace {
class ProbePage : public SettingsPage {
  public:
    static inline int applied = 0;
    static inline int cancelled = 0;
    static inline int reloaded = 0;
    void load() override {}
    void apply() override { ++applied; }
    void cancel() override { ++cancelled; }
    void reload() override { ++reloaded; }
};
}  // namespace

class SettingsWindowTests : public QObject {
    Q_OBJECT
  private slots:
    void closeWaitsAlsoUnderAnotherModal()
    {
        // the window's own dialog is open, another modal window sits on top of it: still wait
        auto* w = new QWidget;
        w->setAttribute(Qt::WA_DeleteOnClose);
        QPointer<QWidget> pw = w;
        w->show();
        auto* own = new QDialog(w);
        own->setModal(true);
        own->show();
        auto* other = new QDialog;  // e.g. one of TeamSpeak's
        other->setModal(true);
        other->show();
        closeWhenNoDialog(w);
        QTest::qWait(400);
        QVERIFY(pw);
        other->close();
        delete other;
        own->close();
        QTRY_VERIFY(!pw);
    }

    void closeWaitsForTheWindowsOwnDialog()
    {
        // a window that closes itself (disconnect) while its own dialog runs exec() would delete that stack dialog
        auto* w = new QWidget;
        w->setAttribute(Qt::WA_DeleteOnClose);
        QPointer<QWidget> pw = w;
        w->show();
        auto* d = new QDialog(w);
        d->setModal(true);
        d->show();
        QCOMPARE(QApplication::activeModalWidget(), d);
        closeWhenNoDialog(w);
        QTest::qWait(400);
        QVERIFY(pw);  // still there while its dialog is open
        d->close();
        QTRY_VERIFY(!pw);  // then it closes (and deletes itself)
        // without a dialog it closes at once
        auto* v = new QWidget;
        v->setAttribute(Qt::WA_DeleteOnClose);
        QPointer<QWidget> pv = v;
        v->show();
        closeWhenNoDialog(v);
        QTRY_VERIFY(!pv);
    }

    void restoreReloadsEveryOpenPage()
    {
        // after "Restore settings" every page already created shows the restored values (else OK writes the old
        // ones back over them)
        SettingsWindow::registerPage({QStringLiteral("zz_probe2"), QStringLiteral("Probe2"), [] { return new ProbePage; }});
        ProbePage::reloaded = 0;
        SettingsWindow::showPage(QStringLiteral("zz_probe2"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        SettingsWindow::reloadAllPages();
        QCOMPARE(ProbePage::reloaded, 1);
        w->close();
        QTRY_VERIFY(!w);
        SettingsWindow::unregisterPage(QStringLiteral("zz_probe2"));
    }

    void closingWithoutOkCancelsWhileWidgetsLive()
    {
        // A page that previews something (Themes) must undo it while the window is still whole: restyling
        // TeamSpeak from a destructor leaves dead widgets in Qt's style-sheet caches (crash on the next restyle).
        SettingsWindow::registerPage({QStringLiteral("zz_probe"), QStringLiteral("Probe"), [] { return new ProbePage; }});
        ProbePage::applied = ProbePage::cancelled = 0;

        SettingsWindow::showPage(QStringLiteral("zz_probe"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        QVERIFY(w);
        w->close();  // Cancel or the close button
        QCOMPARE(ProbePage::cancelled, 1);
        QCOMPARE(ProbePage::applied, 0);
        QTRY_VERIFY(!w);

        // OK keeps the changes: apply, no cancel
        SettingsWindow::showPage(QStringLiteral("zz_probe"));
        w = SettingsWindow::current();
        QVERIFY(w);
        w->findChild<QPushButton*>(QStringLiteral("ok"))->click();
        QCOMPARE(ProbePage::applied, 1);
        QCOMPARE(ProbePage::cancelled, 1);
        QTRY_VERIFY(!w);

        SettingsWindow::unregisterPage(QStringLiteral("zz_probe"));
        QVERIFY(!SettingsWindow::pageTitles().contains(QStringLiteral("Probe")));
    }

    void theWheelScrollsThePageAndChangesNoValue()
    {
        SettingsWindow::registerPage({QStringLiteral("zz_wheel"), QStringLiteral("Wheel"), [] {
                                          auto* page = new ProbePage;
                                          auto* combo = new QComboBox(page);
                                          combo->addItems({"a", "b", "c"});
                                          (new QSpinBox(page))->setValue(5);
                                          return page;
                                      }});
        SettingsWindow::showPage(QStringLiteral("zz_wheel"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        QVERIFY(w);
        auto* page = w->findChild<QWidget*>(QStringLiteral("page_zz_wheel"));
        const auto wheel = [](QWidget* on) {
            QWheelEvent ev(QPointF(3, 3), on->mapToGlobal(QPoint(3, 3)), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QApplication::sendEvent(on, &ev);
        };
        auto* combo = page->findChild<QComboBox*>();
        auto* spin = page->findChild<QSpinBox*>();
        w->findChild<QPushButton*>(QStringLiteral("ok"))->setFocus();
        wheel(combo);
        wheel(spin);
        QCOMPARE(combo->currentIndex(), 0);
        QCOMPARE(spin->value(), 5);
        QVERIFY(!(combo->focusPolicy() & Qt::WheelFocus & ~Qt::StrongFocus));  // the wheel does not give the focus either
        combo->setFocus();  // chosen on purpose
        QTRY_VERIFY(combo->hasFocus());
        wheel(combo);
        QCOMPARE(combo->currentIndex(), 1);
        w->close();
        QTRY_VERIFY(!w);
        SettingsWindow::unregisterPage(QStringLiteral("zz_wheel"));
    }

    void aMinimizedWindowComesBack()
    {
        SettingsWindow::registerPage({QStringLiteral("zz_probe"), QStringLiteral("Probe"), [] { return new ProbePage; }});
        SettingsWindow::showPage(QStringLiteral("zz_probe"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        QVERIFY(w);
        w->showMinimized();
        QVERIFY(w->isMinimized());
        SettingsWindow::showPage(QStringLiteral("zz_probe"));
        QVERIFY(!w->isMinimized());
        w->close();
        QTRY_VERIFY(!w);
        SettingsWindow::unregisterPage(QStringLiteral("zz_probe"));
    }

    void pageListHasGroupHeadings()
    {
        // the pages are grouped by kind: the list says so with headings that cannot be chosen
        faketabs::Scene services;  // another test may have registered the real pages: they read settings
        const QStringList before = SettingsWindow::pageTitles();
        const auto probe = [] { return new ProbePage; };
        const QList<QPair<QString, QString>> pages{{"general", "General"}, {"antimove", "Anti Move"}, {"recording", "Recording Alert"}, {"themes", "Themes"}, {"zz_probe3", "Probe3"}};
        for (const auto& p : pages)
            if (!before.contains(p.second))
                SettingsWindow::registerPage({p.first, p.second, probe});
        SettingsWindow::showPage(QStringLiteral("zz_probe3"));
        QPointer<SettingsWindow> w = SettingsWindow::current();
        auto* list = w->findChild<QListWidget*>(QStringLiteral("pages"));
        auto* stack = w->findChild<QStackedWidget*>();
        QCOMPARE(list->currentItem()->text(), QStringLiteral("Probe3"));
        const auto row = [list](const QString& text) {
            for (int i = 0; i < list->count(); ++i)
                if (list->item(i)->text() == text)
                    return i;
            return -1;
        };
        QCOMPARE(row(QStringLiteral("General")), 0);  // the general pages come first, without a heading
        for (const QString& heading : {QStringLiteral("Protection"), QStringLiteral("Appearance"), QStringLiteral("Other")}) {
            QVERIFY2(row(heading) > 0, qPrintable(heading));
            QVERIFY(!(list->item(row(heading))->flags() & (Qt::ItemIsSelectable | Qt::ItemIsEnabled)));
        }
        QVERIFY(row(QStringLiteral("Protection")) < row(QStringLiteral("Anti Move")));
        QVERIFY(row(QStringLiteral("Anti Move")) < row(QStringLiteral("Recording Alert")));
        QVERIFY(row(QStringLiteral("Recording Alert")) < row(QStringLiteral("Appearance")));
        // choosing a row shows that row's page, whatever headings are above it
        int chosen = 0;
        for (const QString& title : SettingsWindow::pageTitles()) {
            if (before.contains(title))
                continue;  // a real page needs its services
            list->setCurrentRow(row(title));
            QCOMPARE(stack->currentIndex(), SettingsWindow::pageTitles().indexOf(title));
            ++chosen;
        }
        QVERIFY(chosen >= 1);
        // the arrow keys step over a heading
        list->setCurrentRow(row(QStringLiteral("Probe3")));
        QCOMPARE(list->item(list->currentRow() - 1)->text(), QStringLiteral("Other"));
        QTest::keyClick(list, Qt::Key_Up);
        QCOMPARE(list->currentItem()->text(), QStringLiteral("Themes"));
        QCOMPARE(stack->currentIndex(), SettingsWindow::pageTitles().indexOf(QStringLiteral("Themes")));
        // and no key or click chooses one
        const auto onPage = [&] { return list->currentItem() && (list->currentItem()->flags() & Qt::ItemIsEnabled) && list->currentItem()->isSelected(); };
        list->blockSignals(true);  // the list only: real pages need their services
        for (const int key : {Qt::Key_Home, Qt::Key_PageDown, Qt::Key_PageDown, Qt::Key_End, Qt::Key_PageUp, Qt::Key_PageUp, Qt::Key_P, Qt::Key_O}) {
            QTest::keyClick(list, static_cast<Qt::Key>(key));
            QVERIFY2(onPage(), qPrintable(QString::number(key, 16)));
        }
        list->blockSignals(false);
        list->setCurrentRow(row(QStringLiteral("Probe3")));
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, list->visualItemRect(list->item(row(QStringLiteral("Other")))).center());
        QVERIFY(onPage());
        QCOMPARE(list->currentItem()->text(), QStringLiteral("Probe3"));
        w->close();
        QTRY_VERIFY(!w);
        for (const auto& p : pages)
            if (!before.contains(p.second))
                SettingsWindow::unregisterPage(p.first);
    }
};
DOA_TEST(SettingsWindowTests)
#include "test_settings_window.moc"
