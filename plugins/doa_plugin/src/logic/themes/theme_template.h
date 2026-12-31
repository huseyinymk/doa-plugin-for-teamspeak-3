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
#include <QString>

namespace doa {

// Fills a theme file: {{Role}} = #RRGGBB. A token whose role is not in the palette is left as it is.
QString renderTemplate(const QString& tpl, const QHash<QString, QColor>& palette);

// A file of resources/themes by its path there ("theme.qss", "chat.qss", "gfx/down.svg"); empty if there is none.
QString themeTemplate(const QString& relativePath);
QStringList themeImages();  // the names of the icons in gfx

// One of TeamSpeak's own templates (styles/default/*.tpl) with the palette's colors in place of the blue and red in its tool
// tips, which cannot be read on a dark background. The info panel's take every color from the chat style.
QString themedTemplate(QString teamSpeaks, const QHash<QString, QColor>& palette);

// A style sheet's text for comparing: without carriage returns and spaces at the ends.
QString plainStyle(QString css);

// Whether a text document's default style sheet is a chat style DOA may theme: DOA's own (it starts with `doaMark`) or
// one of TeamSpeak's chat style files (`teamSpeakStyles`, each already through plainStyle). Other text boxes with a style
// sheet of their own are left alone. When no TeamSpeak chat style could be read at all, every styled document counts.
bool isChatStyle(const QString& css, const QString& doaMark, const QStringList& teamSpeakStyles);

}  // namespace doa
