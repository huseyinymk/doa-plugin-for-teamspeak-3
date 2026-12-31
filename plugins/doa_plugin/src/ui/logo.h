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
#include <QPixmap>

class QEvent;
class QObject;

namespace doa {

QPixmap logoPixmap(int size);  // the plugin's icon (resources/logo/icon.svg)
QPixmap siteLogoPixmap(int size);  // the logo of the developer's website (resources/logo/yamakoglu-web.svg), `size` high, for a button
QIcon githubIcon(int size, const QPalette& pal);  // GitHub's mark (third_party/octicons) the same way, in the color of a button's text
QIcon logoIcon();  // plain pixmaps: copies live on in TeamSpeak's menus after this DLL is gone

// Puts the logo where TeamSpeak itself offers no place for it, when the widget appears (called by the application's
// event filter): title bars of DOA's windows, the "DOA Plugin" entry of the context menus (and its short name), DOA's row in
// Options > Addons > Plugins.
void placeLogo(QObject* obj, QEvent* ev);
void placeLogoInShownRow();  // at start: the add-on list may be open (its Reload button starts the plugin again)
void removeLogos();  // at shutdown: the logo in TeamSpeak's add-on list

}  // namespace doa
