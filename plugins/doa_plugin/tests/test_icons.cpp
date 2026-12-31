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

#include "core/module.h"
#include "core/modules.h"
#include "ui/glyph_icons.h"
#include "ui/menu_icons.h"
#include "ui/settings_window.h"

#include <QHash>
#include <QSet>
#include <QtTest>

using namespace doa;

namespace {
// Every text that shows up as a DOA menu entry, top submenu or settings page.
QStringList everyIconedText()
{
    QStringList texts;
    for (const auto& m : createModules()) {
        m->init();  // registers settings pages
        for (const MenuItemSpec& s : m->menuItems()) {
            texts << s.text;
            if (!s.topPath.isEmpty())
                texts << s.topPath;
        }
    }
    texts << SettingsWindow::pageTitles();
    texts.removeDuplicates();
    return texts;
}
}  // namespace

class IconTests : public QObject {
    Q_OBJECT
  private slots:
    void everyMenuItemHasAnIcon()
    {
        for (const QString& t : everyIconedText())
            QVERIFY2(menuGlyph(t) != 0, qPrintable(QStringLiteral("no icon for: ") + t));
    }

    void iconsAreUnique()
    {
        // Distinct entries never share a glyph (a page and its menu item are the same entry: "Anti Move" / "Anti Move…").
        QHash<char32_t, QString> seen;
        for (const QString& key : iconedMenuTexts()) {
            const char32_t g = menuGlyph(key);
            QVERIFY2(!seen.contains(g), qPrintable(QStringLiteral("%1 and %2 share a glyph").arg(seen.value(g), key)));
            seen.insert(g, key);
        }
    }

    void titleHasNoIcon()
    {
        QCOMPARE(menuGlyph(QStringLiteral("DOA Plugin")), char32_t(0));
        QCOMPARE(menuGlyph(QStringLiteral("&DOA Plugin")), char32_t(0));
    }

    void glyphIconIsPixmapBased()
    {
        // TeamSpeak's own menus and Qt's style caches keep copies of our icons until the application exits, after
        // the plugin DLL is unloaded: an icon engine implemented in the DLL crashed TeamSpeak on exit. Icons must be
        // plain pixmaps (Qt's own engine), which report their sizes.
        if (glyphFontFamily().isEmpty())
            QSKIP("no icon font on this machine");
        const QIcon icon = glyphIcon(0xE713);
        QVERIFY(!icon.isNull());
        QVERIFY(!icon.availableSizes().isEmpty());
        QVERIFY(!icon.availableSizes(QIcon::Disabled).isEmpty());
    }

    void glyphFontFamilyIsNotOurLiteral()
    {
        // The family name ends up in Qt's global font cache, which TeamSpeak clears after this DLL is unloaded:
        // a string literal of ours there crashed TeamSpeak on exit. It must be Qt's own (heap) string.
        QString family = glyphFontFamily();  // a copy shares the same data (no detach)
        if (family.isEmpty())
            QSKIP("no icon font on this machine");
        QVERIFY(!family.data_ptr()->ref.isStatic());
    }

    void glyphColorFollowsThePalette()
    {
        // Light theme (TeamSpeak default): dark icons; the light-blue selection keeps them dark (not white).
        QPalette light;
        for (auto role : {QPalette::WindowText, QPalette::Text})
            light.setColor(role, Qt::black);
        light.setColor(QPalette::Highlight, QColor(204, 232, 255));
        light.setColor(QPalette::HighlightedText, Qt::white);
        QCOMPARE(glyphColor(light, QIcon::Normal, QPalette::Text), QColor(Qt::black));
        QCOMPARE(glyphColor(light, QIcon::Selected, QPalette::Text), QColor(Qt::black));
        QCOMPARE(glyphColor(light, QIcon::Disabled, QPalette::Text).alpha(), 102);

        // Dark / black theme: light icons, also on a dark selection.
        QPalette dark;
        for (auto role : {QPalette::WindowText, QPalette::Text})
            dark.setColor(role, QColor(230, 230, 230));
        dark.setColor(QPalette::Highlight, QColor(50, 50, 60));
        dark.setColor(QPalette::HighlightedText, Qt::white);
        QCOMPARE(glyphColor(dark, QIcon::Normal, QPalette::WindowText), QColor(230, 230, 230));
        QVERIFY(glyphColor(dark, QIcon::Selected, QPalette::Text).lightness() > 200);
    }

    void ellipsisAndAcceleratorIgnored()
    {
        QCOMPARE(menuGlyph(QStringLiteral("Anti Move…")), menuGlyph(QStringLiteral("Anti Move")));
        QCOMPARE(menuGlyph(QStringLiteral("&Anti Move…")), menuGlyph(QStringLiteral("Anti Move")));
    }
};
DOA_TEST(IconTests)
#include "test_icons.moc"
