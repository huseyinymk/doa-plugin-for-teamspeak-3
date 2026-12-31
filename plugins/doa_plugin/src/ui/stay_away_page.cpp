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
#include "ui/stay_away_page.h"

#include "core/hub.h"
#include "logic/i18n.h"
#include "modules/protection/stay_away.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace doa {

StayAwayPage::StayAwayPage(QWidget* parent) : SettingsPage(parent)
{
    enabled_ = new QCheckBox(i18n("Enable Stay Away: keep other clients out of the channel I am in"), this);
    enabled_->setObjectName(QStringLiteral("enabled"));
    auto* scopeBox = new QGroupBox(i18n("Active on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    auto* ruleBox = new QGroupBox(i18n("When someone joins my channel"), this);
    rule_ = new GuardRuleWidget(false, ruleBox);
    rule_->setObjectName(QStringLiteral("rule"));
    (new QVBoxLayout(ruleBox))->addWidget(rule_);
    auto* note = new QLabel(i18n("Not active in the server's default channel (everyone arrives there) and in the AFK channel of the Away settings. Clients you move in yourself are left alone. A channel with its own Anti Channel Join rule "
                                           "uses that rule instead. Moving and kicking need the matching permissions on the server: with several "
                                           "of your tabs in the channel, the one opened first acts, so its identity needs them."),
                            this);
    note->setWordWrap(true);
    auto* l = new QVBoxLayout(this);
    l->addWidget(enabled_);
    l->addWidget(scopeBox);
    l->addWidget(ruleBox);
    l->addWidget(note);
    l->addStretch(1);
}

void StayAwayPage::load()
{
    const StayAwayConfig c = StayAwayModule::config();
    enabled_->setChecked(c.enabled);
    scope_->setScope(c.scope);
    rule_->setRule(currentServerHandler(), c.rule);
}

void StayAwayPage::apply()
{
    StayAwayConfig c = StayAwayModule::config();
    c.enabled = enabled_->isChecked();
    c.scope = scope_->scope();
    c.rule = rule_->rule();
    StayAwayModule::saveConfig(c);
    emit Hub::instance().protectionSettingsChanged();
}

}  // namespace doa
