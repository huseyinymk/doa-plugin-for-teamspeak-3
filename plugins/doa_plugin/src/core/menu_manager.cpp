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
#include "core/menu_manager.h"

#include "core/crash_guard.h"
#include "core/logger.h"
#include "logic/i18n.h"
#include "ui/dialogs.h"
#include "ui/logo.h"
#include "ui/menu_icons.h"
#include "ui/settings_window.h"

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QRegularExpression>
#include <QTimer>
#include <QTreeView>
#include <cstdlib>
#include <cstring>

namespace doa {

MenuLayout MenuLayout::build(const QList<MenuItemSpec>& specs)
{
    MenuLayout l;
    int nextId = 1;
    for (int i = 0; i < specs.size(); ++i) {
        const MenuItemSpec& s = specs.at(i);
        if (s.type == PLUGIN_MENU_TYPE_GLOBAL) {
            if (!s.topPath.isEmpty()) {
                auto it = std::find_if(l.top.begin(), l.top.end(), [&](const TopNode& n) { return n.submenu == s.topPath; });
                if (it != l.top.end()) {
                    it->children.append(i);
                    continue;
                }
            }
            l.top.append({s.topPath, {i}, s.separatorBefore});
        } else {
            l.sdkItems.append({nextId++, s.type, s.text, s.separatorBefore, i});
        }
    }
    // items placed into another module's group (ids stay those of the registration order)
    for (int i = 0; i < specs.size(); ++i) {
        const MenuItemSpec& s = specs.at(i);
        if (s.type == PLUGIN_MENU_TYPE_GLOBAL || s.placeAfter.isEmpty())
            continue;
        const auto self = std::find_if(l.sdkItems.begin(), l.sdkItems.end(), [i](const SdkItem& it) { return it.specIndex == i; });
        if (self == l.sdkItems.end())
            continue;
        const SdkItem moved = *self;
        l.sdkItems.erase(self);
        const auto anchor = std::find_if(l.sdkItems.begin(), l.sdkItems.end(), [&s](const SdkItem& it) { return it.type == s.type && it.text == s.placeAfter; });
        l.sdkItems.insert(anchor == l.sdkItems.end() ? l.sdkItems.end() : anchor + 1, moved);
    }
    return l;
}

void MenuManager::setSpecs(QList<MenuItemSpec> specs)
{
    specs_ = std::move(specs);
    layout_ = MenuLayout::build(specs_);
}

void MenuManager::fillSdkMenus(PluginMenuItem*** menuItems, char** menuIcon) const
{
    const auto n = static_cast<size_t>(layout_.sdkItems.size());
    *menuItems = static_cast<PluginMenuItem**>(std::malloc(sizeof(PluginMenuItem*) * (n + 1)));
    for (size_t i = 0; i < n; ++i) {
        const auto& item = layout_.sdkItems.at(static_cast<int>(i));
        auto* m = static_cast<PluginMenuItem*>(std::malloc(sizeof(PluginMenuItem)));
        m->type = item.type;
        m->id = item.id;
        const QByteArray text = item.text.toUtf8();
        strncpy_s(m->text, PLUGIN_MENU_BUFSZ, text.constData(), _TRUNCATE);
        m->icon[0] = '\0';
        (*menuItems)[i] = m;
    }
    (*menuItems)[n] = nullptr;
    *menuIcon = nullptr;
}

void MenuManager::fillHotkeys(PluginHotkey*** hotkeys) const
{
    const auto n = static_cast<size_t>(hotkeys_.size());
    *hotkeys = static_cast<PluginHotkey**>(std::malloc(sizeof(PluginHotkey*) * (n + 1)));
    for (size_t i = 0; i < n; ++i) {
        const auto& h = hotkeys_.at(static_cast<int>(i));
        auto* k = static_cast<PluginHotkey*>(std::malloc(sizeof(PluginHotkey)));
        strncpy_s(k->keyword, PLUGIN_HOTKEY_BUFSZ, h.keyword.toUtf8().constData(), _TRUNCATE);
        strncpy_s(k->description, PLUGIN_HOTKEY_BUFSZ, i18n(h.description).toUtf8().constData(), _TRUNCATE);
        (*hotkeys)[i] = k;
    }
    (*hotkeys)[n] = nullptr;
}

void MenuManager::onSdkMenuItem(uint64 sch, PluginMenuType type, int menuItemId, uint64 selectedItemId)
{
    for (const auto& item : layout_.sdkItems) {
        if (item.id == menuItemId && item.type == type) {
            // Never inside TeamSpeak's menu callback: a handler may open a modal dialog, whose event loop would then
            // run inside the callback. Queued to the runtime parent: a click still waiting at shutdown is dropped.
            const int specIndex = item.specIndex;
            postToRuntime([this, specIndex, sch, selectedItemId] { run(specIndex, sch, selectedItemId, "menu"); });
            return;
        }
    }
}

namespace {
QString unavailableText(const QString& what, const Module* owner)
{
    return i18n("\"%1\" is unavailable: module '%2' was disabled after an error. See the DOA Plugin log.").arg(what, owner->id());
}
}  // namespace

bool MenuManager::hotkeyUnavailable(const QString& keyword) const
{
    for (const HotkeySpec& h : hotkeys_) {
        if (h.keyword != keyword || !h.owner || h.owner->enabled())
            continue;
        QString what = i18n(h.description);
        what.remove(QRegularExpression(QStringLiteral("DOA Plugin\\s*[:\uff1a]\\s*"), QRegularExpression::UseUnicodePropertiesOption));  // (as translated)
        printToTab(unavailableText(what, h.owner));
        return true;
    }
    return false;
}

void MenuManager::run(int specIndex, uint64 sch, uint64 selectedId, const char* what)
{
    if (specIndex < 0 || specIndex >= specs_.size())
        return;
    const MenuItemSpec spec = specs_.at(specIndex);  // a copy: the handler runs on its own data
    if (!spec.handler)
        return;
    if (spec.owner && !spec.owner->enabled()) {
        const QString text = unavailableText(i18n(spec.text), spec.owner);
        sch ? printToTab(sch, text) : printToTab(text);
        return;
    }
    CrashGuard::run(spec.owner, what, [&] { spec.handler(sch, selectedId); });
}

void MenuManager::installTopMenu()
{
    if (!filterInstalled_) {  // before the menu bar is there: the context menus need it too (English texts, separators)
        qApp->installEventFilter(this);  // also sees the menu bar's ActionRemoved events
        filterInstalled_ = true;
        placeLogoInShownRow();
    }
    auto* mw = qobject_cast<QMainWindow*>(mainWindowWidget());
    if (!watchdog_) {
        watchdog_ = new QTimer(this);
        connect(watchdog_, &QTimer::timeout, this, &MenuManager::watchMenuBar);
    }
    // At plugin load the main window is still hidden and TeamSpeak replaces its menu bar later;
    // wait until the real menu bar (Connections ... Help) is populated.
    if (!mw || !mw->isVisible() || mw->menuBar()->actions().size() < 2) {
        if (++installAttempts_ == fastTries_)
            logInfo(QStringLiteral("menu"), QStringLiteral("The main window is still hidden; the top menu is added when it opens."));
        watchdog_->start(installAttempts_ < fastTries_ ? fastMs_ : slowMs_);  // never given up: the window may open much later
        return;
    }
    QMenuBar* bar = mw->menuBar();
    bar_ = bar;
    if (!top_) {
        top_ = new QMenu(QStringLiteral("DOA Plugin"), bar);
        top_->setObjectName(QStringLiteral("doa_topmenu"));
        buildTopMenu();
    } else if (top_->parent() != bar) {
        // TeamSpeak replaced its menu bar: the old one (our menu's parent) is about to be deleted, which would take
        // our menu with it. The new bar owns it from now on.
        top_->setParent(bar, top_->windowFlags());
    }
    ensureInMenuBar();
    logInfo(QStringLiteral("menu"), QStringLiteral("Top menu installed (%1 entries, menu bar has %2 menus)").arg(top_->actions().size()).arg(bar->actions().size()));
    installAttempts_ = 0;
    watchdog_->start(slowMs_);
}

// The menu is not in yet, or TeamSpeak replaced the menu bar or deleted our menu: install (again).
void MenuManager::watchMenuBar()
{
    auto* w = qobject_cast<QMainWindow*>(mainWindowWidget());
    if (w && top_ && bar_ && w->menuBar() == bar_) {
        ensureInMenuBar();
        return;
    }
    if (w && installAttempts_ == 0)
        logWarning(QStringLiteral("menu"), QStringLiteral("Menu bar was replaced; reinstalling top menu."));
    installTopMenu();
}

void MenuManager::ensureInMenuBar()
{
    // TeamSpeak rebuilds its menu bar after plugins are loaded (and on some UI changes), which drops
    // foreign menus; re-insert ours before the last menu (Help) whenever it is missing.
    if (!bar_ || !top_)
        return;
    const auto acts = bar_->actions();
    if (acts.contains(top_->menuAction()))
        return;
    if (acts.isEmpty())
        bar_->addMenu(top_);
    else
        bar_->insertMenu(acts.last(), top_);
}

void MenuManager::buildTopMenu()
{
    for (const auto& node : layout_.top) {
        if (node.separatorBefore)
            top_->addSeparator();
        QMenu* target = top_;
        if (!node.submenu.isEmpty())
            target = top_->addMenu(menuIcon(node.submenu), node.submenu);
        for (int idx : node.children) {
            const MenuItemSpec& spec = specs_.at(idx);
            if (spec.separatorBefore && target != top_)
                target->addSeparator();
            QAction* a = target->addAction(menuIcon(spec.text), spec.text);
            const int specIndex = idx;
            connect(a, &QAction::triggered, this, [this, specIndex] {
                const uint64 sch = ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0;
                run(specIndex, sch, 0, "top menu");  // a Qt signal, not a TeamSpeak callback: runs right away
            });
        }
    }
}

void MenuManager::uninstall()
{
    if (filterInstalled_ && qApp) {
        qApp->removeEventFilter(this);
        filterInstalled_ = false;
    }
    removeLogos();
    if (watchdog_)
        watchdog_->stop();
    ensureQueued_ = false;  // a queued re-insert is dropped with the runtime parent
    delete top_;
}

bool MenuManager::eventFilter(QObject* obj, QEvent* ev)
{
    placeLogo(obj, ev);
    if (ev->type() == QEvent::Show && obj->isWidgetType()) {
        auto* w = static_cast<QWidget*>(obj);
        // (not our menus: they open from TeamSpeak's, which run left to right)
        if (w->isWindow() && !qobject_cast<QMenu*>(w) && w->objectName().startsWith(QLatin1String("doa_")))
            w->setLayoutDirection(rightToLeft() ? Qt::RightToLeft : Qt::LeftToRight);
    }
    if (obj == bar_ && (ev->type() == QEvent::ActionRemoved || ev->type() == QEvent::ActionAdded)) {
        if (!ensureQueued_) {
            ensureQueued_ = true;
            postToRuntime([this] {  // dropped at shutdown like every queued call
                ensureQueued_ = false;
                ensureInMenuBar();
            });
        }
        return false;
    }
    if (ev->type() != QEvent::Show)
        return false;
    auto* menu = qobject_cast<QMenu*>(obj);
    if (!menu)
        return false;
    if (translateStandardMenu(menu))  // Qt's edit/scroll-bar menus in DOA's windows follow the Windows language
        return false;
    // Icons in the colours of the menu being shown (its palette follows TeamSpeak's style sheet / theme), and its texts in
    // the chosen language.
    if (top_ && (menu == top_ || menu->parent() == top_)) {
        refreshMenu(menu);
        return false;
    }
    QString title = menu->title();
    title.remove(QLatin1Char('&'));
    if (title != QLatin1String("DOA Plugin"))
        return false;
    refreshMenu(menu);  // the SDK cannot give our context items Qt icons, nor another language later
    // Insert separators into TeamSpeak's "DOA Plugin" context submenu (the SDK cannot create separators).
    if (menu->property("doaSeparated").toBool())
        return false;
    menu->setProperty("doaSeparated", true);
    const auto actions = menu->actions();
    for (QAction* a : actions) {
        const QString text = a->property(kEnglishText).toString();
        for (const auto& item : layout_.sdkItems) {
            if (item.separatorBefore && item.text == text && a != actions.first()) {
                menu->insertSeparator(a);
                break;
            }
        }
    }
    return false;
}

}  // namespace doa
