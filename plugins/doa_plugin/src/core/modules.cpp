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
#include "core/modules.h"

#include "core/plugin.h"
#include "modules/away/away_module.h"
#include "modules/backup/channel_backup.h"
#include "modules/channels/join_when_free.h"
#include "modules/channels/kick_old_self.h"
#include "modules/group_toggle/group_toggle_module.h"
#include "modules/info/extra_info.h"
#include "modules/mass_actions/mass_actions_module.h"
#include "modules/notify/friend_notifier.h"
#include "modules/notify/recording_alert.h"
#include "modules/protection/anti_channel_join.h"
#include "modules/protection/anti_move.h"
#include "modules/protection/follow.h"
#include "modules/protection/last_channel.h"
#include "modules/protection/notifier.h"
#include "modules/protection/spam_blocker.h"
#include "modules/protection/stay_away.h"
#include "modules/settings/settings_module.h"
#include "modules/settings/update_check.h"
#include "modules/themes/theme_engine.h"
#include "modules/tools/chat_logger.h"
#include "modules/tools/client_database.h"
#include "modules/tools/connection_history.h"
#include "modules/tools/ban_manager.h"
#include "modules/tools/copy_tools.h"
#include "modules/tools/event_log_module.h"
#include "modules/tools/multi_move.h"
#include "modules/tools/offline_message.h"
#include "modules/tools/query_console.h"

#include <memory>

namespace doa {

// Order matters: it is the order of the top menu entries and context menu items.
std::vector<std::unique_ptr<Module>> createModules()
{
    std::vector<std::unique_ptr<Module>> m;
    m.push_back(std::make_unique<MassActionsModule>());
    m.push_back(std::make_unique<GroupToggleModule>());
    m.push_back(std::make_unique<AntiMoveModule>());
    m.push_back(std::make_unique<StayAwayModule>());
    m.push_back(std::make_unique<AntiChannelJoinModule>());
    m.push_back(std::make_unique<NotifierModule>());
    m.push_back(std::make_unique<SpamBlockerModule>());
    m.push_back(std::make_unique<FollowModule>());
    m.push_back(std::make_unique<LastChannelModule>());
    m.push_back(std::make_unique<CopyToolsModule>());
    m.push_back(std::make_unique<OfflineMessageModule>());
    m.push_back(std::make_unique<ExtraInfoModule>());
    m.push_back(std::make_unique<ConnectionHistoryModule>());
    m.push_back(std::make_unique<EventLogModule>());
    m.push_back(std::make_unique<QueryConsoleModule>());
    m.push_back(std::make_unique<BanManagerModule>());
    m.push_back(std::make_unique<ChannelBackupModule>());
    m.push_back(std::make_unique<MultiMoveModule>());
    m.push_back(std::make_unique<ClientDatabaseModule>());
    m.push_back(std::make_unique<ChatLoggerModule>());
    m.push_back(std::make_unique<FriendNotifierModule>());
    m.push_back(std::make_unique<RecordingAlertModule>());
    m.push_back(std::make_unique<AwayModule>());
    m.push_back(std::make_unique<JoinWhenFreeModule>());
    m.push_back(std::make_unique<KickOldSelfModule>());
    m.push_back(std::make_unique<ThemeEngineModule>());
    m.push_back(std::make_unique<UpdateCheckModule>());
    m.push_back(std::make_unique<SettingsModule>());  // last: "General Options…" at the bottom
    return m;
}

void registerModules(Plugin& plugin)
{
    for (auto& m : createModules())
        plugin.addModule(std::move(m));
}

void Plugin::registerDefaultModules() { registerModules(*this); }

}  // namespace doa
