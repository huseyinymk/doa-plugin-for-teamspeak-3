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
#include "modules/settings/settings_module.h"

#include "core/server_state.h"
#include "core/trusted_list.h"
#include "logic/i18n.h"
#include "ui/general_page.h"
#include "ui/settings_window.h"
#include "ui/trusted_page.h"

namespace doa {

void SettingsModule::init()
{
    SettingsWindow::registerPage({QStringLiteral("general"), I18N_NOOP("General"), [] { return new GeneralPage; }});
    SettingsWindow::registerPage({QStringLiteral("trusted"), I18N_NOOP("Trusted List"), [] { return new TrustedPage; }});
}

QList<MenuItemSpec> SettingsModule::menuItems()
{
    QList<MenuItemSpec> items;
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("General Options…"), QString(), true,
                  [](uint64, uint64) { SettingsWindow::showPage(QStringLiteral("general")); }});
    items.append({PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Add to / Remove from Trusted List"), QString(), true, [](uint64 sch, uint64 selected) {
                      ServerState& state = Plugin::instance().state();
                      const ClientInfo c = state.client(sch, static_cast<anyID>(selected));
                      if (c.uid.isEmpty()) {
                          printToTab(i18n("Could not read this client's unique ID."));
                          return;
                      }
                      const bool now = Plugin::instance().trusted().toggleClient(c.uid, c.nickname);
                      printToTab(now ? i18n("Added %1 to the Trusted List.").arg(c.nickname)
                                     : i18n("Removed %1 from the Trusted List.").arg(c.nickname));
                  }});
    return items;
}

QList<HotkeySpec> SettingsModule::hotkeys() const { return {{QStringLiteral("doa_general_options"), I18N_NOOP("DOA Plugin: General Options")}}; }

void SettingsModule::onHotkey(const QString& keyword)
{
    if (keyword == QLatin1String("doa_general_options"))
        SettingsWindow::showPage(QStringLiteral("general"));
}

}  // namespace doa
