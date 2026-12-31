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

#include <QIcon>
#include <QPalette>
#include <QString>
#include <QStringList>

class QMenu;

namespace doa {

// Glyph (Segoe Fluent Icons codepoint) for a DOA menu entry, top submenu or settings page; 0 = no icon.
// A trailing "…" and '&' accelerators are ignored, so a page and its menu item ("Anti Move" / "Anti Move…") share one.
char32_t menuGlyph(const QString& menuText);

// Every entry of the table (normalised texts).
QStringList iconedMenuTexts();

// Icon for that entry drawn for a widget with palette `pal` (see glyphColor); the one-argument form uses the
// application palette.
QIcon menuIcon(const QString& menuText, const QPalette& pal, QPalette::ColorRole textRole);
QIcon menuIcon(const QString& menuText);

// The English text of a menu's action, kept as a property while the shown one is translated.
inline constexpr char kEnglishText[] = "doa_english";

// A menu's actions in the chosen language, with icons in the colours of that menu's palette (when it is about to show).
void refreshMenu(QMenu* menu);

}  // namespace doa
