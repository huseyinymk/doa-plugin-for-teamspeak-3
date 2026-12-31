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
#pragma once

#include <QColor>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

namespace doa {

// A named color of the themes (resources/themes/roles.json).
struct ColorRole {
    QString id, label;
    QString kind;  // background, border, text, accent, icon
    QColor dark;   // its color in the Dark theme
};
const QList<ColorRole>& colorRoles();

enum class PaletteBase { Dark, Black, Light };
// Dark = roles.json; Black = Dark with black backgrounds (main background #000000) and dimmer borders;
// Light = light backgrounds with dark text (a copy of Normal starts from it; close to TeamSpeak's look, not identical).
QHash<QString, QColor> basePalette(PaletteBase base);

// A theme preset. Built-in: "normal" (TeamSpeak's own look, nothing rendered), "dark", "black" — read-only.
// User presets keep their base ("dark", "black", "light") and only the colors changed from it.
struct ThemePreset {
    QString id, name, base;
    bool builtIn = false;
    QHash<QString, QColor> colors;

    QJsonObject toJson() const;
    static ThemePreset fromJson(const QJsonObject& o);  // invalid colors dropped
};
QList<ThemePreset> builtInPresets();
QColor presetColor(const ThemePreset& p, const QString& role);
QHash<QString, QColor> presetPalette(const ThemePreset& p);  // every role (empty for Normal)
// A user copy: of Normal -> base "light"; of Dark/Black -> that base; of a user preset -> its base and colors.
ThemePreset duplicatePreset(const ThemePreset& p, const QString& name, const QString& id);

// Editing: "u<n>" ids, names unique without case ("Dark copy 2"), colors stored only where they differ from the base.
QString newPresetId(const QList<ThemePreset>& all);
QString uniquePresetName(const QList<ThemePreset>& all, const QString& wanted);
bool presetNameFree(const QList<ThemePreset>& all, const QString& name, const QString& exceptId);
void setPresetColor(ThemePreset& p, const QString& role, const QColor& color);

// 8 hex characters that change with any role color (names the folder of a palette's rendered images).
QString paletteKey(const QHash<QString, QColor>& palette);

}  // namespace doa
