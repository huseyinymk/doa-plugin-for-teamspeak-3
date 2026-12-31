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
#include "modules/mass_actions/mass_actions_module.h"

#include "core/hub.h"
#include "logic/i18n.h"
#include "modules/mass_actions/common.h"
#include "modules/mass_actions/messaging.h"
#include "modules/mass_actions/moves.h"
#include "modules/mass_actions/punish.h"

namespace doa {

MassActionsModule::MassActionsModule() { mass::setMassModule(this); }  // later callbacks run under its CrashGuard

QList<MenuItemSpec> MassActionsModule::menuItems()
{
    const QString sub = I18N_NOOP("Mass Actions");
    QList<MenuItemSpec> items;
    // Top menu "Mass Actions" (order = menu order)
    items += mass::messagingTopItems();
    items += mass::moveTopItems();
    items += mass::punishTopItems();
    items.append({PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Cancel Running Action"), sub, false, [](uint64, uint64) { emit Hub::instance().cancelRequested(); }});
    // Channel context menu
    items += mass::messagingChannelItems();
    items += mass::moveChannelItems();
    items += mass::punishChannelItems();
    return items;
}

QList<HotkeySpec> MassActionsModule::hotkeys() const
{
    return {{QStringLiteral("doa_poke_all"), I18N_NOOP("DOA Plugin: Poke All Clients")},
            {QStringLiteral("doa_message_all"), I18N_NOOP("DOA Plugin: Message All Clients")},
            {QStringLiteral("doa_move_all_to_me"), I18N_NOOP("DOA Plugin: Move All Clients to My Channel")},
            {QStringLiteral("doa_cancel"), I18N_NOOP("DOA Plugin: Cancel Running Action")}};
}

void MassActionsModule::onHotkey(const QString& keyword)
{
    const uint64 sch = mass::currentSch();
    if (keyword == QLatin1String("doa_poke_all"))
        mass::pokeAll(sch);
    else if (keyword == QLatin1String("doa_message_all"))
        mass::messageAll(sch);
    else if (keyword == QLatin1String("doa_move_all_to_me"))
        mass::moveAllToMe(sch);
    else if (keyword == QLatin1String("doa_cancel"))
        emit Hub::instance().cancelRequested();
}

}  // namespace doa
