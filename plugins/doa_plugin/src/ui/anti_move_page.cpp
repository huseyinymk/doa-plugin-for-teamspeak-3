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
#include "ui/anti_move_page.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/protection/anti_move.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace doa {

AntiMovePage::AntiMovePage(QWidget* parent) : SettingsPage(parent)
{
    enabled_ = new QCheckBox(i18n("Enable Anti Move: return to my channel when someone else moves me"), this);
    enabled_->setObjectName(QStringLiteral("enabled"));
    auto* scopeBox = new QGroupBox(i18n("Active on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    exemptTrusted_ = new QCheckBox(i18n("Clients on the Trusted List may move me"), this);
    exemptTrusted_->setObjectName(QStringLiteral("exemptTrusted"));
    onKick_ = new QCheckBox(i18n("Also return when I am kicked from a channel"), this);
    onKick_->setObjectName(QStringLiteral("returnOnChannelKick"));
    auto* allowedBox = new QGroupBox(i18n("Allowed target channels on this server (e.g. AFK channel)"), this);
    allowed_ = new ChannelChecklist(allowedBox);
    allowed_->setObjectName(QStringLiteral("allowedChannels"));
    allowedNote_ = new QLabel(allowedBox);
    allowedNote_->setTextFormat(Qt::PlainText);
    auto* al = new QVBoxLayout(allowedBox);
    al->addWidget(allowedNote_);
    al->addWidget(allowed_);
    notify_ = new NotifyActionWidget(i18n("Tell the client who moved me"), QStringLiteral("{mover} {channel} {me}"), this);
    notify_->setObjectName(QStringLiteral("notifyMover"));
    auto* note = new QLabel(i18n("If your channel has a password and your permissions do not let you skip it, TeamSpeak cannot move you back."), this);
    note->setWordWrap(true);
    auto* l = new QVBoxLayout(this);
    l->addWidget(enabled_);
    l->addWidget(scopeBox);
    l->addWidget(exemptTrusted_);
    l->addWidget(onKick_);
    l->addWidget(allowedBox, 1);
    l->addWidget(notify_);
    l->addWidget(note);
}

void AntiMovePage::load()
{
    const AntiMoveConfig c = AntiMoveModule::config();
    enabled_->setChecked(c.enabled);
    scope_->setScope(c.scope);
    exemptTrusted_->setChecked(c.exemptTrusted);
    onKick_->setChecked(c.returnOnChannelKick);
    notify_->setAction(c.notifyMover);
    ServerState& st = Plugin::instance().state();
    const uint64 sch = currentServerHandler();
    if (st.connected(sch)) {
        serverUid_ = st.serverUid(sch);
        allowedNote_->setText(i18n("Server: %1").arg(st.serverName(sch)));
        allowed_->load(sch, AntiMoveModule::allowedChannels(serverUid_));
        allowed_->setEnabled(true);
    } else {
        serverUid_.clear();
        allowedNote_->setText(i18n("Not connected: connect to a server to choose its allowed channels."));
        allowed_->setEnabled(false);
    }
}

void AntiMovePage::channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    if (!serverUid_.isEmpty() && serverUid == serverUid_)
        allowed_->channelsRecreated(oldToNew);
}

void AntiMovePage::apply()
{
    AntiMoveConfig c = AntiMoveModule::config();
    c.enabled = enabled_->isChecked();
    c.scope = scope_->scope();
    c.exemptTrusted = exemptTrusted_->isChecked();
    c.returnOnChannelKick = onKick_->isChecked();
    c.notifyMover = notify_->action();
    AntiMoveModule::saveConfig(c);
    if (!serverUid_.isEmpty())
        AntiMoveModule::saveAllowedChannels(serverUid_, allowed_->checked());
}

}  // namespace doa
