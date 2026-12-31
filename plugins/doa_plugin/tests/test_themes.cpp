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

#include "logic/themes/palette.h"
#include "logic/themes/theme_template.h"

#include <QRegularExpression>
#include <QSet>
#include <QtTest>

#include <cmath>

using namespace doa;

namespace {
double luminance(const QColor& c)
{
    const auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
}
double contrast(const QColor& a, const QColor& b)
{
    const double la = luminance(a), lb = luminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}
QStringList themeFiles()
{
    QStringList files{"theme.qss", "chat.qss"};
    for (const QString& name : themeImages())
        files << "gfx/" + name;
    return files;
}
}  // namespace
class ThemeTests : public QObject {
    Q_OBJECT
  private slots:
    void everyColorComesFromTheEditableRoles()
    {
        // a color written into a theme file would stay as it is in Black, Light and the user's own themes
        QSet<QString> roles, used;
        for (const ColorRole& r : colorRoles()) {
            QVERIFY2(r.dark.isValid(), qPrintable(r.id));
            roles << r.id;
        }
        QVERIFY(roles.size() > 20);
        QVERIFY(themeFiles().size() > 20);
        static const QRegularExpression token("\\{\\{(\\w+)\\}\\}"), literal("#[0-9A-Fa-f]{3,8}\\b|rgba?\\(|\\b(white|black|red|blue|gray)\\s*;");
        for (const QString& file : themeFiles()) {
            QString text = themeTemplate(file);
            QVERIFY2(!text.isEmpty(), qPrintable(file));
            text.remove(QRegularExpression("/\\*.*?\\*/|<!--.*?-->", QRegularExpression::DotMatchesEverythingOption));
            QVERIFY2(!literal.match(text).hasMatch(), qPrintable(file + ": " + literal.match(text).captured()));
            for (auto it = token.globalMatch(text); it.hasNext();)
                used << it.next().captured(1);
        }
        QCOMPARE(used - roles, QSet<QString>());
        QCOMPARE(roles - used, QSet<QString>());  // offered in the editor without any effect
    }

    void everyIconOfTheStyleSheetExists()
    {
        static const QRegularExpression icon("styles:images/([\\w.]+)");
        QSet<QString> wanted;
        const QString qss = themeTemplate("theme.qss");
        for (auto it = icon.globalMatch(qss); it.hasNext();)
            wanted << it.next().captured(1);
        const QStringList all = themeImages();
        QCOMPARE(wanted, QSet<QString>(all.cbegin(), all.cend()));
        QCOMPARE(qss.count("url("), qss.count("url(styles:images/"));  // nothing from anywhere else
    }

    void textCanBeReadInEveryBase()
    {
        for (PaletteBase base : {PaletteBase::Dark, PaletteBase::Black, PaletteBase::Light}) {
            const QHash<QString, QColor> p = basePalette(base);
            const auto check = [&](const char* text, const char* back, double least) {
                const double c = contrast(p.value(text), p.value(back));
                return c >= least ? QString() : QString("base %1: %2 on %3 has a contrast of only %4").arg(int(base)).arg(text, back).arg(c);
            };
            for (const char* back : {"MainBackground", "Panel", "HeaderPanel", "AlternateRow", "InputBackground", "ButtonBackground", "Hover", "Pressed"})
                QCOMPARE(check("Text", back, 7), QString());
            for (const char* back : {"Selection", "Pressed", "Panel"})
                QCOMPARE(check("BrightText", back, 7), QString());
            for (const char* text : {"Link", "Good", "Bad", "MutedText"})
                QCOMPARE(check(text, "Panel", 4.5), QString());
            for (const char* back : {"Accent", "AccentHover"})
                QCOMPARE(check("AccentText", back, 4.5), QString());
            QCOMPARE(check("DisabledText", "MainBackground", 2.5), QString());  // paler, but still there
        }
    }

    void toolTipsGetReadableColors()
    {
        const QHash<QString, QColor> dark = basePalette(PaletteBase::Dark);
        const QString link = dark.value("Link").name(), bad = dark.value("Bad").name();
        QCOMPARE(themedTemplate(".blue {\n color: blue;\n}\n.red { color:red; } <font style=\"color:darkRed\">%%NAME%%", dark),
                 ".blue {\n color: " + link + ";\n}\n.red { color: " + bad + "; } <font style=\"color: " + bad + "\">%%NAME%%");
        QCOMPARE(themedTemplate("<td class=\"blue\">reddish: blueish</td>", dark), QString("<td class=\"blue\">reddish: blueish</td>"));
    }

    void renderFillsKnownRolesOnly()
    {
        const QHash<QString, QColor> red{{"Text", QColor(255, 0, 171)}};
        QCOMPARE(renderTemplate("a {{Text}} b {{Text}}", red), QString("a #FF00AB b #FF00AB"));
        QCOMPARE(renderTemplate("{{NoSuchRole}} {{Text", red), QString("{{NoSuchRole}} {{Text"));  // left as it is
    }
    void presetIdsAreSafeFolderNames()
    {
        // an id from global.json becomes a folder under styles\doa that DOA deletes again: only DOA's own form
        for (const char* bad : {"..", "../x", "a/b", "a\\b", "", "u", "u12a", "C:", "dark"})
            QVERIFY2(ThemePreset::fromJson(QJsonObject{{"id", bad}, {"name", "X"}}).id.isEmpty() ||
                         ThemePreset::fromJson(QJsonObject{{"id", bad}, {"name", "X"}}).builtIn,
                     bad);
        QCOMPARE(ThemePreset::fromJson(QJsonObject{{"id", "u12"}, {"name", "X"}}).id, QString("u12"));
        QCOMPARE(ThemePreset::fromJson(QJsonObject{{"id", "u12"}, {"name", "X"}}).builtIn, false);
    }

    void presetFallbackAndReadOnly()
    {
        const QList<ThemePreset> builtIn = builtInPresets();
        QCOMPARE(builtIn.size(), 3);
        QCOMPARE(builtIn.at(0).id, QString("normal"));
        QCOMPARE(builtIn.at(1).id, QString("dark"));
        QCOMPARE(builtIn.at(2).id, QString("black"));
        QVERIFY(std::all_of(builtIn.cbegin(), builtIn.cend(), [](const ThemePreset& p) { return p.builtIn; }));
        // a user preset: invalid colors are dropped, missing ones come from the base
        const ThemePreset p = ThemePreset::fromJson(QJsonObject{{"id", "u1"}, {"name", "Mine"}, {"base", "dark"},
                                                               {"colors", QJsonObject{{"Text", "#zzz"}, {"Accent", "#FF0000"}}}});
        QVERIFY(!p.builtIn);
        QCOMPARE(presetColor(p, "Text"), basePalette(PaletteBase::Dark).value("Text"));
        QCOMPARE(presetColor(p, "Accent"), QColor(255, 0, 0));
        QCOMPARE(ThemePreset::fromJson(p.toJson()).colors.size(), 1);
        // "Normal" itself draws nothing; a copy of it uses the light palette
        QCOMPARE(duplicatePreset(builtIn.at(0), "Light copy", "u2").base, QString("light"));
        QCOMPARE(duplicatePreset(builtIn.at(2), "Black copy", "u3").base, QString("black"));
    }

    void presetEditing()
    {
        const QList<ThemePreset> all = builtInPresets();
        // ids and names stay unique
        QCOMPARE(newPresetId(all), QString("u1"));
        QList<ThemePreset> more = all;
        more << duplicatePreset(all.at(1), "Dark copy", "u1");
        QCOMPARE(newPresetId(more), QString("u2"));
        QCOMPARE(uniquePresetName(more, "Dark copy"), QString("Dark copy 2"));
        QCOMPARE(uniquePresetName(more, "Mine"), QString("Mine"));
        QVERIFY(!presetNameFree(more, "dark", QString()));  // names compare without case
        QVERIFY(presetNameFree(more, "Dark copy", "u1"));   // its own name
        QVERIFY(!presetNameFree(more, "  ", QString()));
        QVERIFY(presetNameFree(more, "Night", QString()));
        more << duplicatePreset(all.at(1), "Copy %1", "u2");
        QCOMPARE(uniquePresetName(more, "Copy %1"), QString("Copy %1 2"));
        // only colors that differ from the base are stored
        ThemePreset p = more.last();
        setPresetColor(p, "MainBackground", QColor("#112233"));
        QCOMPARE(presetColor(p, "MainBackground"), QColor("#112233"));
        QCOMPARE(p.colors.size(), 1);
        setPresetColor(p, "MainBackground", basePalette(PaletteBase::Dark).value("MainBackground"));
        QVERIFY(p.colors.isEmpty());
        setPresetColor(p, "NoSuchRole", QColor("#112233"));
        QVERIFY(p.colors.isEmpty());
    }

    void imageFolderFollowsPalette()
    {
        // TeamSpeak caches images by path (and seconds-resolution file time): a palette gets its own image folder,
        // so a changed icon color reaches the screen at once
        const QHash<QString, QColor> dark = basePalette(PaletteBase::Dark);
        QHash<QString, QColor> arrow = dark;
        arrow.insert("ArrowIcon", QColor("#FF0000"));
        QCOMPARE(paletteKey(dark), paletteKey(basePalette(PaletteBase::Dark)));
        QVERIFY(paletteKey(dark) != paletteKey(arrow));
        QCOMPARE(paletteKey(dark).size(), 8);
    }

    void blackIsDarkStructureWithBlackBackgrounds()
    {
        const QHash<QString, QColor> dark = basePalette(PaletteBase::Dark), black = basePalette(PaletteBase::Black);
        QCOMPARE(black.value("MainBackground"), QColor(0, 0, 0));
        QCOMPARE(black.value("Text"), dark.value("Text"));
        QCOMPARE(black.value("Accent"), dark.value("Accent"));
        for (const ColorRole& r : colorRoles())
            if (r.kind == QLatin1String("background") || r.kind == QLatin1String("border"))
                QVERIFY2(black.value(r.id).lightness() <= dark.value(r.id).lightness(), qPrintable(r.id));
        // the light palette: light backgrounds, dark text
        const QHash<QString, QColor> light = basePalette(PaletteBase::Light);
        QVERIFY(light.value("MainBackground").lightness() > 180);
        QVERIFY(light.value("Text").lightness() < 80);
        // Bright Text is the text on selected rows, hovered menu items, tabs and the slider handle: dark as well
        QVERIFY(light.value("BrightText").lightness() < 80);
        QVERIFY(light.value("Selection").lightness() - light.value("BrightText").lightness() > 120);
    }

    void onlyTeamSpeakChatStylesAreThemed()
    {
        const QString mark = "/* DOA mark */\n";
        const QString ts = "p { color: black; }\n.Body { margin: 0; }\n";
        const QStringList known{plainStyle(ts), QString()};
        QVERIFY(isChatStyle(mark + "p { color: white; }", mark, known));  // DOA's own
        QVERIFY(isChatStyle(ts, mark, known));                              // TeamSpeak's file
        QVERIFY(isChatStyle(QString(ts).replace("\n", "\r\n") + "  ", mark, known));  // line ends, spaces
        QVERIFY(!isChatStyle("QTextEdit { font: 9pt; }", mark, known));     // someone else's document
        QVERIFY(!isChatStyle(QString(), mark, known));
        // no TeamSpeak chat style could be read: every styled document counts (the earlier behaviour)
        QVERIFY(isChatStyle("anything", mark, {}));
        QVERIFY(!isChatStyle(QString(), mark, {}));
    }
};
DOA_TEST(ThemeTests)
#include "test_themes.moc"
