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

#include "core/module.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>

class QMenu;
class QMenuBar;
class QTimer;

namespace doa {

// Pure layout: which specs become SDK context-menu items (ids) and how the top menu is grouped.
struct MenuLayout {
    struct SdkItem {
        int id = 0;  // 1..N, stable by registration order
        PluginMenuType type = PLUGIN_MENU_TYPE_CHANNEL;
        QString text;
        bool separatorBefore = false;
        int specIndex = -1;
    };
    struct TopNode {
        QString submenu;     // "" = items directly in the DOA Plugin menu
        QList<int> children; // spec indexes
        bool separatorBefore = false;
    };
    QList<SdkItem> sdkItems;
    QList<TopNode> top;

    static MenuLayout build(const QList<MenuItemSpec>& specs);
};

// Builds the top menu bar entry "DOA Plugin" (before Help) and the SDK context menus,
// dispatches clicks, inserts separators into the SDK "DOA Plugin" submenus, and registers hotkeys.
class MenuManager : public QObject {
    Q_OBJECT
  public:
    void setSpecs(QList<MenuItemSpec> specs);
    void setHotkeys(QList<HotkeySpec> hotkeys) { hotkeys_ = std::move(hotkeys); }

    // ts3plugin_initMenus / ts3plugin_initHotkeys (memory freed by TeamSpeak via ts3plugin_freeMemory)
    // The context menus' items: TeamSpeak gets the English texts once, at the start; the event filter shows them translated.
    void fillSdkMenus(PluginMenuItem*** menuItems, char** menuIcon) const;
    void fillHotkeys(PluginHotkey*** hotkeys) const;
    void onSdkMenuItem(uint64 sch, PluginMenuType type, int menuItemId, uint64 selectedItemId);
    // true: the hotkey belongs to a module CrashGuard disabled (the user is told, as for its menu items).
    bool hotkeyUnavailable(const QString& keyword) const;

    // Adds the top menu once TeamSpeak's main window shows its menu bar, however late that is (TeamSpeak may start
    // into the tray), and keeps it there.
    void installTopMenu();
    void setInstallTiming(int fastMs, int fastTries, int slowMs) { fastMs_ = fastMs; fastTries_ = fastTries; slowMs_ = slowMs; }  // tests
    void uninstall();

    bool eventFilter(QObject* obj, QEvent* ev) override;

  private:
    // Runs a spec's handler under CrashGuard (its module is disabled on an exception); a disabled module's item only
    // says so.
    void run(int specIndex, uint64 sch, uint64 selectedId, const char* what);
    void buildTopMenu();
    void ensureInMenuBar();
    void watchMenuBar();
    QList<MenuItemSpec> specs_;
    MenuLayout layout_;
    QList<HotkeySpec> hotkeys_;
    QPointer<QMenu> top_;
    QPointer<QMenuBar> bar_;
    bool ensureQueued_ = false;
    QTimer* watchdog_ = nullptr;  // the only timer: tries to install the menu, then watches that it stays
    bool filterInstalled_ = false;
    int installAttempts_ = 0;  // since the menu was last in place
    int fastMs_ = 500, fastTries_ = 120, slowMs_ = 2000;  // a minute of quick tries, then slowly
};

}  // namespace doa
