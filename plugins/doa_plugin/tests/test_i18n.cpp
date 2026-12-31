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
#include "core/general_settings.h"
#include "fake_tabs.h"
#include "logic/i18n.h"
#include "ui/general_page.h"
#include "ui/glyph_icons.h"
#include "ui/menu_icons.h"
#include "ui/settings_window.h"
#include "ui/spam_blocker_page.h"
#include "ui/trusted_page.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMenu>
#include <QSet>
#include <QTabBar>
#include <QTabWidget>
#include <QTextLayout>
#include <QtTest>

using namespace doa;

// The languages of the interface. (That every text is translated is checked by scripts/update-translations.ps1 -Check.)
class I18nTests : public QObject {
    Q_OBJECT
  private slots:
    void cleanup() { setLanguage("en"); }

    void everyLanguageHasItsTexts()
    {
        QCOMPARE(languages().size(), 29);
        QCOMPARE(languages().first().code, QString("en"));
        QSet<QString> names, cancel;
        for (const Language& l : languages()) {
            setLanguage(l.code);
            QCOMPARE(currentLanguage(), l.code);
            QVERIFY(!l.name.isEmpty());
            names << l.name;
            const QString text = i18n("Undo Last Mass Ban");
            QVERIFY(!text.isEmpty());
            QVERIFY2(l.code == "en" || text != "Undo Last Mass Ban", qPrintable(l.code));
            cancel << text;
        }
        QCOMPARE(names.size(), 29);
        QVERIFY(cancel.size() >= 28);
        QCOMPARE(QStringLiteral("ar fa he ur"), [] {
            QStringList rtl;
            for (const Language& l : languages())
                if (l.rightToLeft)
                    rtl << l.code;
            return rtl.join(' ');
        }());
    }

    void menuPathsStartWhereTheUserLooks()
    {
        // TeamSpeak has a "Tools" menu of its own: "Tools > …" alone would be looked for there
        QFile f(":/doa/i18n/de.json");
        QVERIFY(f.open(QIODevice::ReadOnly));
        int paths = 0;
        for (const QString& text : QJsonDocument::fromJson(f.readAll()).object().keys())
            if (text.contains("Tools > ")) {
                ++paths;
                QVERIFY2(text.contains("DOA Plugin > Tools > "), qPrintable(text));
            }
        QVERIFY(paths);
    }

    void aCountedTextIsNotCountedTwice_data()
    {
        QTest::addColumn<QString>("counter");
        QTest::newRow("ko") << QString::fromUtf8("%1\xea\xb0\x9c");
        QTest::newRow("bn") << QString::fromUtf8("%1\xe0\xa6\x9f\xe0\xa6\xbf");
        QTest::newRow("th") << QString::fromUtf8("%1 \xe0\xb8\xa3\xe0\xb8\xb2\xe0\xb8\xa2\xe0\xb8\x81\xe0\xb8\xb2\xe0\xb8\xa3");
    }
    void aCountedTextIsNotCountedTwice()
    {
        // %1 is "3 ban entries", with the language's counter word in it already
        QFETCH(QString, counter);
        setLanguage(QTest::currentDataTag());
        const QString text = i18n("%1 recorded; use Mass Actions > Undo Last Mass Ban to remove them.");
        QVERIFY(text.contains("%1") && !text.contains("recorded"));
        QVERIFY2(!text.contains(counter), qPrintable(text));
    }

    void aTextWithoutTranslationStaysEnglish()
    {
        setLanguage("tr");
        QCOMPARE(i18n("no such text"), QString("no such text"));
        QCOMPARE(i18nc("context", "no such text"), QString("no such text"));
        QVERIFY(i18n("Cancel") != "Cancel");
        setLanguage("en");
        QCOMPARE(i18n("Cancel"), QString("Cancel"));
    }

    void windowsLanguageIsMatched_data()
    {
        QTest::addColumn<QStringList>("windows");
        QTest::addColumn<QString>("code");
        QTest::newRow("turkish") << QStringList{"tr-TR", "tr-Latn-TR"} << "tr";
        QTest::newRow("traditional chinese") << QStringList{"zh-Hant-HK"} << "zh_TW";
        QTest::newRow("taiwan") << QStringList{"zh-TW"} << "zh_TW";
        QTest::newRow("simplified chinese") << QStringList{"zh-CN", "zh-Hans-CN"} << "zh_CN";
        QTest::newRow("simplified chinese of Hong Kong") << QStringList{"zh-Hans-HK"} << "zh_CN";
        QTest::newRow("portugal") << QStringList{"pt-PT"} << "pt_BR";
        QTest::newRow("second choice") << QStringList{"fi-FI", "sv-SE", "en-US"} << "sv";
        QTest::newRow("english before others") << QStringList{"en-US", "de-DE"} << "en";
        QTest::newRow("none") << QStringList{"fi-FI"} << "en";
        QTest::newRow("nothing") << QStringList{} << "en";
    }
    void windowsLanguageIsMatched()
    {
        QFETCH(QStringList, windows);
        QFETCH(QString, code);
        QCOMPARE(matchLanguage(windows), code);
    }

    void anUnknownSettingMeansTheLanguageOfWindows()
    {
        setLanguage("xx");
        const QString automatic = currentLanguage();
        setLanguage("");
        QCOMPARE(currentLanguage(), automatic);
    }

    void menusAreShownInTheChosenLanguage()
    {
        // TeamSpeak gets the context menu's texts once, in English; another language must not need a restart
        MenuManager menus;
        menus.installTopMenu();
        QMenu ours("DOA Plugin");
        QAction* poke = ours.addAction("Poke All Clients in Channel…");
        const auto shown = [&] {
            ours.popup(QPoint(0, 0));
            const QString text = poke->text();
            ours.close();
            return text;
        };
        QCOMPARE(shown(), QString("Poke All Clients in Channel…"));
        setLanguage("de");
        const QString german = shown();
        QVERIFY(german != "Poke All Clients in Channel…");
        QCOMPARE(german, i18n("Poke All Clients in Channel…"));
        QCOMPARE(poke->property(kEnglishText).toString(), QString("Poke All Clients in Channel…"));
        QCOMPARE(poke->icon().isNull(), glyphFontFamily().isEmpty());  // the icon goes by the English text
        setLanguage("en");
        QCOMPARE(shown(), QString("Poke All Clients in Channel…"));
        menus.uninstall();
    }

    void arabicWindowsAreMirrored()
    {
        MenuManager menus;
        menus.installTopMenu();
        QWidget window, other;
        window.setObjectName("doa_window");
        QMenu menu;
        menu.setObjectName("doa_topmenu");
        auto* child = new QWidget(&window);
        setLanguage("ar");
        window.show();
        other.show();
        QCOMPARE(child->layoutDirection(), Qt::RightToLeft);
        QCOMPARE(other.layoutDirection(), Qt::LeftToRight);  // TeamSpeak's own
        menu.popup(QPoint(0, 0));
        QCOMPARE(menu.layoutDirection(), Qt::LeftToRight);  // opens from TeamSpeak's menu bar; mirrored, its arrows covered the texts
        menu.close();
        window.hide();
        setLanguage("de");
        window.show();
        QCOMPARE(child->layoutDirection(), Qt::LeftToRight);
        menus.uninstall();
    }

    void rightToLeftSentencesKeepTheirPunctuation()
    {
        // Qt draws buttons, check boxes and menus left to right in TeamSpeak: "…" was on the wrong side of Arabic texts
        const auto x = [](const QString& text, QChar c) {
            QTextLayout layout(text);
            QTextOption leftToRight;
            leftToRight.setTextDirection(Qt::LeftToRight);
            layout.setTextOption(leftToRight);
            layout.beginLayout();
            const QTextLine line = layout.createLine();
            layout.endLayout();
            const int at = text.indexOf(c);
            return (line.cursorToX(at) + line.cursorToX(at + 1)) / 2;
        };
        const QChar dots(0x2026);
        for (const char* code : {"ar", "fa", "he", "ur"}) {
            setLanguage(code);
            const QString text = i18n("Backup Settings…"), plain = withoutDirectionMarks(text);
            QVERIFY(text != plain);
            QVERIFY(plain.endsWith(dots));
            QVERIFY2(x(plain, dots) > x(plain, plain.at(0)), code);  // the fault, without the marks
            QVERIFY2(x(text, dots) < x(text, plain.at(0)), code);
            QCOMPARE(i18n(" min"), withoutDirectionMarks(i18n(" min")));  // a part of a line stays as it is
        }
        setLanguage("de");
        QCOMPARE(i18n("Backup Settings…"), withoutDirectionMarks(i18n("Backup Settings…")));
    }

    void everyTabFitsInTheWindow()
    {
        // the settings window takes the size its page asks for: the last tab was cut off in Russian
        faketabs::Scene scene;
        SpamBlockerPage spam;
        TrustedPage trusted;
        for (QWidget* page : {static_cast<QWidget*>(&spam), static_cast<QWidget*>(&trusted)}) {
            auto* tabs = page->findChild<QTabWidget*>();
            QVERIFY(tabs);
            tabs->setTabText(0, QString(500, QChar('W')));
            QVERIFY(page->sizeHint().width() >= tabs->tabBar()->tabRect(0).width());
            QVERIFY(tabs->minimumSizeHint().width() >= tabs->tabBar()->sizeHint().width());
        }
    }

    void theStoredLanguageAppliesAfterARestore()
    {
        // "Restore Settings" showed the backup's language on the page, but the interface kept the old one
        faketabs::Scene scene;
        GeneralSettings g = GeneralSettings::load(Plugin::instance().settings());
        g.language = "de";
        g.save(Plugin::instance().settings());
        SettingsWindow::languageChanged();
        QCOMPARE(currentLanguage(), QString("de"));
    }

    void theSettingChangesTheOpenSettingsWindow()
    {
        faketabs::Scene scene;
        SettingsWindow::registerPage({"general", I18N_NOOP("General"), [] { return new GeneralPage; }});
        SettingsWindow::showPage("general");
        auto* combo = SettingsWindow::current()->findChild<QComboBox*>("language");
        QVERIFY(combo);
        QCOMPARE(combo->count(), 30);  // automatic and 29 languages
        combo->setCurrentIndex(combo->findData("tr"));
        SettingsWindow::current()->findChild<QWidget*>("apply")->setFocus();
        QMetaObject::invokeMethod(SettingsWindow::current()->findChild<QObject*>("apply"), "click");
        QCOMPARE(currentLanguage(), QString("tr"));
        QTRY_COMPARE(SettingsWindow::current()->windowTitle(), i18n("DOA Plugin Settings"));
        QVERIFY(SettingsWindow::current()->windowTitle() != "DOA Plugin Settings");
        combo = SettingsWindow::current()->findChild<QComboBox*>("language");
        QCOMPARE(combo->currentData().toString(), QString("tr"));  // stored
        delete SettingsWindow::current();
    }
};
DOA_TEST(I18nTests)
#include "test_i18n.moc"
