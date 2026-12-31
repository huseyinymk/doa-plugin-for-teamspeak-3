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
#include "fake_tabs.h"
#include "modules/protection/context.h"
#include "modules/themes/theme_engine.h"
#include "ui/themes_page.h"

#include <QAbstractButton>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QMainWindow>
#include <QPushButton>
#include <QScopeGuard>
#include <QTabBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextEdit>
#include <QtTest>

using namespace doa;
using namespace faketabs;

// TeamSpeak's classes: a tab widget with a tab bar of its own, and the close buttons on its tabs (the style sheets name it)
class ImprovedTabBar : public QTabBar {
    Q_OBJECT
  public:
    using QTabBar::QTabBar;
};
class ChatTabWidget : public QTabWidget {
    Q_OBJECT
  public:
    explicit ChatTabWidget(QWidget* parent) : QTabWidget(parent) { setTabBar(new ImprovedTabBar(this)); }
};
class ImprovedTabBarCloseButton : public QAbstractButton {
    Q_OBJECT
  public:
    using QAbstractButton::QAbstractButton;
    void paintEvent(QPaintEvent*) override {}
};

namespace {
const char* const kTeamSpeakStyle = "QMainWindow { background: #fefefe; }";  // stands for TeamSpeak's own style sheet

void store(const QString& active, const QList<ThemePreset>& user = {})
{
    QJsonArray list;
    for (const ThemePreset& p : user)
        list.append(p.toJson());
    prot::saveGlobalSection(QStringLiteral("themes"), {{QStringLiteral("active"), active}, {QStringLiteral("presets"), list}});
}

ThemePreset userPreset(const QString& id, const QString& background)
{
    ThemePreset p = duplicatePreset(builtInPresets().at(1), QStringLiteral("Mine"), id);
    setPresetColor(p, QStringLiteral("MainBackground"), QColor(background));
    return p;
}

// TeamSpeak's main window is on screen with its own style sheet; the engine runs with the saved theme.
struct Setup {
    Scene scene;
    QMainWindow mainWindow;
    ThemeEngineModule engine;
    explicit Setup(const QString& active, const QList<ThemePreset>& user = {})
    {
        mainWindow.show();
        qApp->setStyleSheet(QString::fromLatin1(kTeamSpeakStyle));
        store(active, user);
        engine.init();
        runDelayed(engine);
    }
    ~Setup()
    {
        engine.shutdown();
        qApp->setStyleSheet(QString());
        setChatTextColor(QString());
    }
    QString file(const QString& rel) const { return QDir(scene.path()).filePath(QStringLiteral("styles/") + rel); }
    QStringList imageFolders() const { return QDir(file(QStringLiteral("doa"))).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name); }
};
}  // namespace

// The theme engine and the Themes page against a simulated TeamSpeak.
class ThemeEngineTests : public QObject {
    Q_OBJECT
  private slots:
    void restoredSettingsChangeTheTheme()
    {
        // General > Restore Settings brings back another active theme: TeamSpeak shows it at once
        Setup s(QStringLiteral("dark"));
        const QString dark = qApp->styleSheet();
        QVERIFY(dark != QLatin1String(kTeamSpeakStyle));
        store(QStringLiteral("black"));
        emit Hub::instance().protectionSettingsChanged();
        QCOMPARE(qApp->styleSheet(), dark);  // never restyled inside the signal (a button is still being clicked)
        QTRY_VERIFY(qApp->styleSheet() != dark);
        const QString black = qApp->styleSheet();
        // the same theme with other colors (a user preset) as well
        store(QStringLiteral("u1"), {userPreset(QStringLiteral("u1"), QStringLiteral("#112233"))});
        emit Hub::instance().protectionSettingsChanged();
        QTRY_VERIFY(qApp->styleSheet().contains(QStringLiteral("#112233"), Qt::CaseInsensitive));
        store(QStringLiteral("u1"), {userPreset(QStringLiteral("u1"), QStringLiteral("#445566"))});
        emit Hub::instance().protectionSettingsChanged();
        QTRY_VERIFY(qApp->styleSheet().contains(QStringLiteral("#445566"), Qt::CaseInsensitive));
        // Normal: TeamSpeak's own look
        store(QStringLiteral("normal"));
        emit Hub::instance().protectionSettingsChanged();
        QTRY_COMPARE(qApp->styleSheet(), QString::fromLatin1(kTeamSpeakStyle));
        QVERIFY(black != dark);
    }

    void otherSettingsLeaveAPreviewAlone()
    {
        // another page is applied while the Themes page shows an unsaved preview
        Setup s(QStringLiteral("dark"));
        s.engine.preview(builtInPresets().at(2));
        const QString black = qApp->styleSheet();
        emit Hub::instance().protectionSettingsChanged();
        QTest::qWait(50);
        QCOMPARE(qApp->styleSheet(), black);
    }

    void restoreEndsThePagesPreview()
    {
        // the Themes page previews Black, then a backup with the same saved theme is restored
        Setup s(QStringLiteral("dark"));
        const QString dark = qApp->styleSheet();
        ThemesPage page;
        page.load();
        auto* list = page.findChild<QListWidget*>(QStringLiteral("presets"));
        list->setCurrentRow(2);
        QTRY_VERIFY(qApp->styleSheet() != dark);
        page.reload();
        emit Hub::instance().protectionSettingsChanged();
        QTRY_COMPARE(qApp->styleSheet(), dark);
        QCOMPARE(list->currentRow(), 1);
        // a preview that was only waiting is dropped as well
        list->setCurrentRow(2);
        page.reload();
        QTest::qWait(ThemesPage::kPreviewDelayMs + 100);
        QCOMPARE(qApp->styleSheet(), dark);
    }

    void teamSpeaksNewDesignTakesOver()
    {
        // Options > Design while a DOA theme is on: TeamSpeak sets its own style sheet. DOA's dark chat style, chat
        // color and files must not stay under it.
        Setup s(QStringLiteral("dark"));
        QVERIFY(QFile::exists(s.file(QStringLiteral("default_chat.qss"))));
        const QString own = QStringLiteral("p { color: #010203; }");
        QTextEdit chat(&s.mainWindow);
        chat.document()->setDefaultStyleSheet(own);
        chat.document()->setProperty("doa_original_css", own);  // a chat document the engine has themed
        s.engine.infoText(1, 0, PLUGIN_SERVER);                  // TeamSpeak refills its info panel: a sweep follows
        QTRY_VERIFY(chat.document()->defaultStyleSheet() != own);

        const QString design = QStringLiteral("QMainWindow { background: #abcdef; }");
        qApp->setStyleSheet(design);
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTRY_COMPARE(chat.document()->defaultStyleSheet(), own);
        QCOMPARE(qApp->styleSheet(), design);
        QVERIFY(!QFile::exists(s.file(QStringLiteral("default_chat.qss"))));
        // the stored theme stays (see below), so it is back at the next start: the message says so
        QVERIFY2(!g_printed.filter(QStringLiteral("off until TeamSpeak starts again")).isEmpty(), qPrintable(g_printed.join('|')));
        g_printed.clear();
        printToTab(1, QStringLiteral("x"));
        QVERIFY2(!g_printed.last().contains(QStringLiteral("[color=")), qPrintable(g_printed.last()));

        // the saved theme is still Dark: OK puts it back on screen from the Themes page, not from another page
        ThemesPage page;
        page.load();
        page.apply();  // OK while another page is shown
        QCOMPARE(qApp->styleSheet(), design);
        page.show();
        page.apply();
        QVERIFY(qApp->styleSheet() != design);
        // and Normal then means the design chosen last
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(qApp->styleSheet(), design);
    }

    void theSameDesignAgainIsNoNewDesign()
    {
        // TeamSpeak may set its style sheet again although nothing changed (Options): DOA's theme stays on, and comes back
        // by itself soon
        Setup s(QStringLiteral("dark"));
        const QString dark = qApp->styleSheet();
        qApp->setStyleSheet(QString::fromLatin1(kTeamSpeakStyle));
        QTRY_COMPARE(qApp->styleSheet(), dark);
        QVERIFY2(!printed(QStringLiteral("is off")), qPrintable(g_printed.join('|')));
        QVERIFY(QFile::exists(s.file(QStringLiteral("default_chat.qss"))));
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(qApp->styleSheet(), QString::fromLatin1(kTeamSpeakStyle));
    }

    void aDesignOnlyLookedAtInOptionsChangesNothing()
    {
        // Options > Design: another design is chosen there and then cancelled; what is left when Options closes counts
        Setup s(QStringLiteral("dark"));
        const QString dark = qApp->styleSheet();
        const QString design = QStringLiteral("QMainWindow { background: #abcdef; }");
        QDialog options(&s.mainWindow);
        options.setObjectName(QStringLiteral("OptionsDialog"));
        options.show();
        qApp->setStyleSheet(design);
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTest::qWait(500);
        QCOMPARE(qApp->styleSheet(), design);
        QVERIFY2(!printed(QStringLiteral("is off")), qPrintable(g_printed.join('|')));
        qApp->setStyleSheet(QString::fromLatin1(kTeamSpeakStyle));  // Cancel
        options.close();
        QTRY_COMPARE(qApp->styleSheet(), dark);
        // chosen and kept: DOA's theme steps back
        options.show();
        qApp->setStyleSheet(design);
        options.close();
        QTRY_VERIFY(printed(QStringLiteral("the theme Dark is off")));
        QCOMPARE(qApp->styleSheet(), design);
    }

    void startWaitsForTeamSpeaksOwnStyle()
    {
        // a slow start: three seconds after the plugin was loaded TeamSpeak has no main window and no style sheet yet. A
        // theme put on then would be replaced by TeamSpeak's style, which would look like a new design.
        Scene scene;
        store(QStringLiteral("dark"));
        ThemeEngineModule engine;
        engine.init();
        runDelayed(engine);
        QCOMPARE(qApp->styleSheet(), QString());
        QMainWindow mainWindow;
        mainWindow.show();
        runDelayed(engine);
        QCOMPARE(qApp->styleSheet(), QString());
        qApp->setStyleSheet(QString::fromLatin1(kTeamSpeakStyle));
        runDelayed(engine);
        QVERIFY(qApp->styleSheet().size() > 1000);
        engine.setActive(QStringLiteral("normal"));
        QCOMPARE(qApp->styleSheet(), QString::fromLatin1(kTeamSpeakStyle));
        engine.shutdown();
        qApp->setStyleSheet(QString());
    }

    void startLeavesAPreviewAlone()
    {
        // the Themes page was quicker than the delayed start
        Scene scene;
        QMainWindow mainWindow;
        mainWindow.show();
        qApp->setStyleSheet(QString::fromLatin1(kTeamSpeakStyle));
        store(QStringLiteral("dark"));
        ThemeEngineModule engine;
        engine.init();
        engine.preview(builtInPresets().at(2));
        const QString black = qApp->styleSheet();
        runDelayed(engine);
        QCOMPARE(qApp->styleSheet(), black);
        engine.shutdown();
        QCOMPARE(qApp->styleSheet(), QString::fromLatin1(kTeamSpeakStyle));
        qApp->setStyleSheet(QString());
    }

    void newDesignsChatStyleStays()
    {
        // TeamSpeak gives its chat documents the new design's chat style: not replaced by the old design's
        Setup s(QStringLiteral("dark"));
        const QString own = QStringLiteral("p { color: #010203; }"), next = QStringLiteral("p { color: #0a0b0c; }");
        QTextEdit chat(&s.mainWindow);
        chat.document()->setDefaultStyleSheet(own);
        chat.document()->setProperty("doa_original_css", own);
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTRY_VERIFY(chat.document()->defaultStyleSheet() != own);
        qApp->setStyleSheet(QStringLiteral("QMainWindow { background: #abcdef; }"));
        chat.document()->setDefaultStyleSheet(next);
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTRY_VERIFY(printed(QStringLiteral("is off")));
        QCOMPARE(chat.document()->defaultStyleSheet(), next);
        // the same while a theme is on: themed at the next sweep, its own style again afterwards
        s.engine.setActive(QStringLiteral("dark"));
        QVERIFY(chat.document()->defaultStyleSheet() != next);
        chat.document()->setDefaultStyleSheet(own);
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(chat.document()->defaultStyleSheet(), own);
    }

    void additionsToTheStyleSheetStay()
    {
        // another plugin added rules to the style sheet on screen: DOA's theme is still on, and Normal takes only DOA's
        // part away
        Setup s(QStringLiteral("dark"));
        const QString extra = QStringLiteral("\nQLabel#theirs { color: #123456; }");
        qApp->setStyleSheet(qApp->styleSheet() + extra);
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTest::qWait(400);
        QVERIFY2(!printed(QStringLiteral("is off")), qPrintable(g_printed.join('|')));
        s.engine.setActive(QStringLiteral("black"));
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(qApp->styleSheet(), kTeamSpeakStyle + extra);
    }

    void normalGivesTheTabsTheirLookBack()
    {
        // a style sheet writes its "qproperty-" values into the widgets, and Qt leaves them there when it goes
        Setup s(QStringLiteral("normal"));
        QWidget page;
        auto* bar = new QTabBar(&page);
        bar->addTab(QStringLiteral("a"));
        auto* close = new ImprovedTabBarCloseButton(bar);
        auto* tabs = new QTabWidget(&page);
        auto* chats = new ChatTabWidget(&page);
        page.show();
        const QSize icon = close->iconSize();
        QVERIFY(bar->drawBase() && !tabs->tabBar()->drawBase() && chats->tabBar()->drawBase());
        s.engine.setActive(QStringLiteral("dark"));
        QCOMPARE(close->iconSize(), QSize(1, 1));  // the theme draws its own cross
        QVERIFY(!bar->drawBase() && !chats->tabBar()->drawBase());
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(close->iconSize(), icon);
        QVERIFY(bar->drawBase());
        QVERIFY(!tabs->tabBar()->drawBase());
        QVERIFY(chats->tabBar()->drawBase());
    }

    void filesAnotherTeamSpeakRemovedComeBack()
    {
        // a second TeamSpeak (-nosingleinstance) with the same theme quits and takes DOA's files with it
        Setup s(QStringLiteral("dark"));
        const QString chat = s.file(QStringLiteral("default_chat.qss"));
        QVERIFY(QFile::remove(chat));
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTRY_VERIFY(QFile::exists(chat));
        s.engine.setActive(QStringLiteral("normal"));
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTest::qWait(400);
        QVERIFY(!QFile::exists(chat));
    }

    void aThemeSwitchedOffElsewhereDoesNotComeBack()
    {
        // two TeamSpeaks with Dark, and Normal is chosen in the other one: it removes the files and must stay without them
        Setup s(QStringLiteral("dark"));
        const QString chat = s.file(QStringLiteral("default_chat.qss"));
        const QString settings = QDir(Plugin::instance().settings().dir()).filePath(QStringLiteral("global.json"));
        QFile f(settings);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        f.close();
        QJsonObject themes = o.value(QStringLiteral("themes")).toObject();
        QCOMPARE(themes.value(QStringLiteral("active")).toString(), QStringLiteral("dark"));
        themes.insert(QStringLiteral("active"), QStringLiteral("normal"));
        o.insert(QStringLiteral("themes"), themes);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(o).toJson());
        f.close();
        QVERIFY(QFile::remove(chat));
        s.engine.infoText(1, 0, PLUGIN_SERVER);
        QTest::qWait(400);
        QVERIFY(!QFile::exists(chat));
    }

    void teamSpeaksInfoPanelKeepsItsTemplates()
    {
        // As soon as the user's styles\default folder exists, TeamSpeak takes its templates from there alone: with the tool
        // tips only, or with an empty folder left behind, its info panel stayed empty ("clientinfo template not found").
        const QStringList names{QStringLiteral("channelinfo.tpl"), QStringLiteral("clientinfo.tpl"), QStringLiteral("serverinfo.tpl"),
                                QStringLiteral("tree_tooltip_channel.tpl"), QStringLiteral("tree_tooltip_client.tpl")};
        const QString own = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("styles/default"));  // TeamSpeak's
        QVERIFY(QDir().mkpath(own));
        const auto cleanup = qScopeGuard([&own] { QDir(QFileInfo(own).path()).removeRecursively(); });
        const auto write = [](const QString& path, const QString& text) {
            QFile f(path);
            return f.open(QIODevice::WriteOnly) && f.write(text.toUtf8()) > 0;
        };
        const auto read = [](const QString& path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
        };
        for (const QString& name : names)
            QVERIFY(write(QDir(own).filePath(name), QStringLiteral("<p>%1</p>").arg(name)));
        Setup s(QStringLiteral("dark"));
        const QString folder = s.file(QStringLiteral("default"));
        for (const QString& name : names)
            QVERIFY2(read(QDir(folder).filePath(name)).endsWith(QStringLiteral("<p>%1</p>").arg(name)), qPrintable(name));
        s.engine.setActive(QStringLiteral("normal"));
        QVERIFY(!QDir(folder).exists());
        // an empty folder an earlier version left behind goes at the next start
        s.engine.shutdown();
        QVERIFY(QDir().mkpath(folder));
        s.engine.init();
        QVERIFY(!QDir(folder).exists());
        // somebody's own template stays as it is, and so does its folder
        QVERIFY(QDir().mkpath(folder));
        QVERIFY(write(QDir(folder).filePath(names.at(1)), QStringLiteral("mine")));
        s.engine.setActive(QStringLiteral("dark"));
        QCOMPARE(QDir(folder).entryList(QDir::Files, QDir::Name), names);
        s.engine.setActive(QStringLiteral("normal"));
        QCOMPARE(QDir(folder).entryList(QDir::Files), QStringList{names.at(1)});
        QCOMPARE(read(QDir(folder).filePath(names.at(1))), QStringLiteral("mine"));
        // the plugin is switched off while a theme is on
        QVERIFY(QFile::remove(QDir(folder).filePath(names.at(1))));
        s.engine.setActive(QStringLiteral("dark"));
        QVERIFY(QDir(folder).exists());
        s.engine.shutdown();
        QVERIFY(!QDir(folder).exists());
        s.engine.init();
    }

    void previewFoldersOfUnsavedPresetsGo()
    {
        Setup s(QStringLiteral("dark"));
        s.engine.preview(userPreset(QStringLiteral("u7"), QStringLiteral("#112233")));
        QVERIFY(s.imageFolders().contains(QStringLiteral("u7")));
        s.engine.revertPreview();  // Cancel
        QCOMPARE(s.imageFolders(), QStringList{QStringLiteral("dark")});
        // left over from an earlier session (TeamSpeak was closed while a preview was on)
        QVERIFY(QDir().mkpath(s.file(QStringLiteral("doa/u9/old/gfx"))));
        s.engine.shutdown();
        s.engine.init();
        QVERIFY(!s.imageFolders().contains(QStringLiteral("u9")));
    }
};
DOA_TEST(ThemeEngineTests)
#include "test_theme_engine.moc"
