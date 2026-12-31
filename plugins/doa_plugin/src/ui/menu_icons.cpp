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
#include "ui/menu_icons.h"

#include "logic/i18n.h"
#include "ui/glyph_icons.h"

#include <QAction>
#include <QApplication>
#include <QMenu>

#include <QHash>
#include <QPair>
#include <QVector>

namespace doa {

namespace {
// One distinct glyph per entry, chosen from a rendered sheet of the font.
const QVector<QPair<QString, char32_t>>& table()
{
    static const QVector<QPair<QString, char32_t>> t = {
        // top submenus
        {QStringLiteral("Mass Actions"), 0xE716},  // people
        {QStringLiteral("Protection"), 0xEA18},    // shield
        {QStringLiteral("Tools"), 0xE90F},         // wrench
        // Mass Actions
        {QStringLiteral("Poke All Clients"), 0xEA8F},                      // bell
        {QStringLiteral("Message All Clients"), 0xE8BD},                   // message
        {QStringLiteral("Offline Message All Clients"), 0xE715},           // mail
        {QStringLiteral("Message All Channels"), 0xE8F2},                  // chat bubbles
        {QStringLiteral("Move All Clients to My Channel"), 0xE8B5},        // arrow into bar
        {QStringLiteral("Move Server Group to My Channel"), 0xE902},       // group
        {QStringLiteral("Kick All Clients from Their Channels"), 0xE89F},  // out of the box
        {QStringLiteral("Kick All Clients from Server"), 0xE7E8},          // power
        {QStringLiteral("Ban All Clients from Server"), 0xE733},           // blocked
        {QStringLiteral("Delete All Channels"), 0xE74D},                   // trash
        {QStringLiteral("Undo Last Mass Ban"), 0xE7A7},                    // undo
        {QStringLiteral("Undo Delete All Channels"), 0xE72C},              // circular arrows (restore)
        {QStringLiteral("Cancel Running Action"), 0xE711},                 // cancel
        // channel menu
        {QStringLiteral("Message All Clients in Channel"), 0xE90A},      // comment
        {QStringLiteral("Poke All Clients in Channel"), 0xE781},         // siren
        {QStringLiteral("Move Clients to My Channel"), 0xE8B6},          // double arrow into bar
        {QStringLiteral("Move My Channel's Clients Here"), 0xE8A0},      // into the box
        {QStringLiteral("Move All Clients from Server Here"), 0xE896},   // download arrow
        {QStringLiteral("Move Selected Clients Here"), 0xE7C9},          // pointer
        {QStringLiteral("Give Talk Power to Clients in Channel"), 0xE720},  // microphone
        {QStringLiteral("Kick Clients from Channel"), 0xEA49},           // box with arrow
        {QStringLiteral("Channel Ban Clients"), 0xE8F8},                 // blocked contact
        {QStringLiteral("Kick Clients from Server"), 0xEA39},            // circled x
        {QStringLiteral("Ban Clients from Server"), 0xE8D8},             // crossed circle
        {QStringLiteral("Anti Channel Join"), 0xEA0D},                   // window with shield
        {QStringLiteral("Channel Notifier"), 0xE789},                    // megaphone
        {QStringLiteral("Copy Channel Name"), 0xE8C8},                   // copy
        {QStringLiteral("Copy Channel Description"), 0xE77F},            // clipboard
        {QStringLiteral("Backup This Channel Now"), 0xE74E},             // save
        {QStringLiteral("Join When Free"), 0xE823},                      // clock
        {QStringLiteral("Cancel Join When Free"), 0xE894},               // clear
        // client menu
        {QStringLiteral("Add to / Remove from Trusted List"), 0xE8E1},  // thumbs up
        {QStringLiteral("Add/Remove Server Group by ID"), 0xE8EC},      // tag
        {QStringLiteral("Follow / Unfollow"), 0xE805},                  // walking person
        {QStringLiteral("Copy Unique ID"), 0xE8D7},                     // key
        {QStringLiteral("Send Offline Message"), 0xE8C3},               // open envelope
        {QStringLiteral("Nickname History"), 0xE8AC},                   // rename
        {QStringLiteral("Client Notes"), 0xE70B},                       // quick note
        {QStringLiteral("Add to / Remove from Friends"), 0xE8FA},       // add friend
        // top level, Protection, Tools
        {QStringLiteral("General Options"), 0xE713},              // gear
        {QStringLiteral("Return to Last Channel"), 0xE72B},       // back
        {QStringLiteral("Set Away / Back"), 0xE708},              // moon
        {QStringLiteral("Themes"), 0xE790},                       // palette
        {QStringLiteral("Anti Move"), 0xE7C2},                    // move arrows
        {QStringLiteral("Stay Away"), 0xE730},                    // shield with !
        {QStringLiteral("Spam Blocker"), 0xE7ED},                 // bell crossed out
        {QStringLiteral("Recording Alert"), 0xE7C8},              // record
        {QStringLiteral("Show Blocked Messages"), 0xE890},        // eye
        {QStringLiteral("Connection History"), 0xE81C},           // history clock
        {QStringLiteral("Event Log"), 0xE8FD},                    // bulleted list
        {QStringLiteral("Query Console"), 0xE756},                // command prompt
        {QStringLiteral("Ban List Manager"), 0xE72E},             // lock
        {QStringLiteral("Recreate Deleted Channels"), 0xE8F4},    // new folder
        {QStringLiteral("Find Client"), 0xE721},                  // magnifier
        {QStringLiteral("Chat Log"), 0xE8A5},                     // document
        {QStringLiteral("Friends"), 0xE77B},                      // contact card
        {QStringLiteral("Send Offline Message by UID"), 0xE724},  // send
        // settings pages without a menu item of the same name
        {QStringLiteral("General"), 0xE713},       // = General Options
        {QStringLiteral("Trusted List"), 0xE8FB},  // check mark
        {QStringLiteral("Extra Info"), 0xE946},    // info
        {QStringLiteral("Chat Logger"), 0xE8A5},   // = Chat Log
        {QStringLiteral("Friend Notifier"), 0xE77B},  // = Friends
        {QStringLiteral("Away and Auto Reply"), 0xE708},  // = Set Away / Back
    };
    return t;
}

// Entries that intentionally share a glyph (the same feature under two names).
bool isAlias(const QString& key) { return key == QLatin1String("General") || key == QLatin1String("Chat Logger") || key == QLatin1String("Friend Notifier") ||
                                             key == QLatin1String("Away and Auto Reply"); }

constexpr int kMaxCachedMenuIcons = 400;  // about six full color sets of every entry

QString normalise(QString text)
{
    text.remove(QLatin1Char('&'));
    text = text.trimmed();
    if (text.endsWith(QChar(0x2026)))
        text.chop(1);
    if (text.endsWith(QLatin1String("...")))
        text.chop(3);
    return text.trimmed();
}
}  // namespace

char32_t menuGlyph(const QString& menuText)
{
    static const QHash<QString, char32_t> byText = [] {
        QHash<QString, char32_t> h;
        for (const auto& [text, glyph] : table())
            h.insert(text, glyph);
        return h;
    }();
    return byText.value(normalise(menuText), 0);
}

QStringList iconedMenuTexts()
{
    QStringList out;
    for (const auto& [text, glyph] : table())
        if (!isAlias(text))
            out << text;
    return out;
}

QIcon menuIcon(const QString& menuText, const QPalette& pal, QPalette::ColorRole textRole)
{
    // Rendered once per glyph and colour set (context menus ask on every opening).
    static QHash<QString, QIcon> cache;
    const char32_t g = menuGlyph(menuText);
    if (g == 0)
        return QIcon();
    const QString key = QStringLiteral("%1/%2/%3")
                            .arg(static_cast<uint>(g))
                            .arg(glyphColor(pal, QIcon::Normal, textRole).rgba())
                            .arg(glyphColor(pal, QIcon::Selected, textRole).rgba());
    auto it = cache.find(key);
    if (it == cache.end()) {
        // every previewed theme color adds a set: start over now and then (icons in use keep their own copy)
        if (cache.size() >= kMaxCachedMenuIcons)
            cache.clear();
        it = cache.insert(key, glyphIcon(g, pal, textRole));
    }
    return it.value();
}

QIcon menuIcon(const QString& menuText) { return menuIcon(menuText, qApp ? qApp->palette() : QPalette(), QPalette::WindowText); }

void refreshMenu(QMenu* menu)
{
    for (QAction* a : menu->actions()) {
        if (a->isSeparator())
            continue;
        if (!a->property(kEnglishText).isValid())
            a->setProperty(kEnglishText, a->text());
        const QString english = a->property(kEnglishText).toString();
        // Uses the menu's own (style-sheet polished) palette: light icons on a dark theme, dark on a light one.
        if (menuGlyph(english) != 0)
            a->setIcon(menuIcon(english, menu->palette(), QPalette::WindowText));
        if (const QString text = i18n(english); text != a->text())
            a->setText(text);
    }
}
}  // namespace doa
