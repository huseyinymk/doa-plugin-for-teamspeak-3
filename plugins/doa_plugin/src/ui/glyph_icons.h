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
#include <QIcon>
#include <QPalette>
#include <QString>

namespace doa {

// Windows' own icon font: "Segoe Fluent Icons" (Windows 11), else "Segoe MDL2 Assets" (Windows 10); empty if neither.
QString glyphFontFamily();

// Colour of an icon on a widget with palette `pal`: its text colour (`textRole`: WindowText for menus, Text for
// lists), so icons follow TeamSpeak's style sheets and dark themes. Selected rows get whichever of the text and the
// highlighted-text colour stands out more against the selection colour. Disabled: 40% opacity.
QColor glyphColor(const QPalette& pal, QIcon::Mode mode, QPalette::ColorRole textRole);

// One glyph of that font as a pixmap icon (16–48 px; normal, selected, disabled), with strokes thickened so they
// read well on any background. Empty icon when codepoint is 0 or no icon font exists.
QIcon glyphIcon(char32_t codepoint, const QPalette& pal, QPalette::ColorRole textRole);
QIcon glyphIcon(char32_t codepoint);  // application palette, WindowText

}  // namespace doa
