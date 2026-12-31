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
#include "ui/anti_channel_join_page.h"

#include "core/hub.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/backup/backup_queue.h"
#include "logic/i18n.h"
#include "modules/protection/anti_channel_join.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

namespace doa {

uint64 AntiChannelJoinPage::pendingSch_ = 0;
uint64 AntiChannelJoinPage::pendingChannel_ = 0;
QPointer<AntiChannelJoinPage> AntiChannelJoinPage::instance_;

AntiChannelJoinPage::AntiChannelJoinPage(QWidget* parent) : SettingsPage(parent)
{
    instance_ = this;
    serverNote_ = new QLabel(this);
    serverNote_->setTextFormat(Qt::PlainText);
    serverNote_->setWordWrap(true);
    channels_ = new QListWidget(this);
    channels_->setObjectName(QStringLiteral("channels"));
    channels_->setMinimumWidth(240);
    enabled_ = new QCheckBox(i18n("Protect this channel"), this);
    enabled_->setObjectName(QStringLiteral("ruleEnabled"));
    rule_ = new GuardRuleWidget(true, this);
    rule_->setObjectName(QStringLiteral("rule"));
    auto* note = new QLabel(i18n("Clients you move in yourself are left alone. TeamSpeak does not give plugins channel passwords, "
                                           "so this works on top of them. Moving and kicking need the matching permissions: with several tabs on "
                                           "one server, the one opened first acts (of those that see the channel), so its identity needs them."),
                            this);
    note->setWordWrap(true);

    auto* right = new QVBoxLayout;
    right->addWidget(enabled_);
    right->addWidget(rule_);
    right->addStretch(1);
    auto* row = new QHBoxLayout;
    row->addWidget(channels_, 2);
    row->addLayout(right, 3);
    auto* l = new QVBoxLayout(this);
    l->addWidget(serverNote_);
    l->addLayout(row, 1);
    l->addWidget(note);

    connect(channels_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (showing_)
            return;
        storeCurrent();
        current_ = row >= 0 ? channels_->item(row)->data(Qt::UserRole).toULongLong() : 0;
        showCurrent();
    });
    connect(enabled_, &QCheckBox::toggled, rule_, &QWidget::setEnabled);
}

AntiChannelJoinPage::~AntiChannelJoinPage()
{
    if (instance_ == this)
        instance_ = nullptr;
}

void AntiChannelJoinPage::openFor(uint64 sch, uint64 channel)
{
    pendingSch_ = sch;
    pendingChannel_ = channel;
    SettingsWindow::showPage(QStringLiteral("antichanneljoin"));  // a new page picks up the pending channel in load()
    if (instance_ && pendingChannel_) {
        if (instance_->sch_ != sch || instance_->serverUid_ != Plugin::instance().state().serverUid(sch))
            instance_->loadServer(sch);
        instance_->selectChannel(channel);
        pendingSch_ = pendingChannel_ = 0;
    }
}

void AntiChannelJoinPage::reload()
{
    edited_.clear();  // unapplied edits belong to the settings before the restore
    orphans_.clear();
    serverUid_.clear();
    load();
}

void AntiChannelJoinPage::channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    const auto follow = [&oldToNew](QMap<uint64, GuardRule>& rules) {
        rules = remapKeys(rules, oldToNew);
        for (GuardRule& r : rules)
            r.targetChannel = oldToNew.value(r.targetChannel, r.targetChannel);
    };
    if (const auto it = edited_.find(serverUid); it != edited_.end())
        follow(it.value());
    if (serverUid != serverUid_)
        return;
    storeCurrent();
    follow(rules_);
    const uint64 shown = oldToNew.value(current_, current_);
    current_ = 0;
    rebuildChannelList();
    selectChannel(shown);
    showCurrent();
}

void AntiChannelJoinPage::load()
{
    loadServer(pendingSch_ ? pendingSch_ : currentServerHandler());
    selectChannel(pendingChannel_);
    pendingSch_ = pendingChannel_ = 0;
}

void AntiChannelJoinPage::loadServer(uint64 sch)
{
    // Unapplied edits of the server shown so far are kept until Apply/OK (or Cancel) of the window.
    if (!serverUid_.isEmpty()) {
        storeCurrent();
        edited_[serverUid_] = rules_;
    }
    ServerState& st = Plugin::instance().state();
    rules_.clear();
    current_ = 0;
    sch_ = sch;
    serverUid_ = st.connected(sch) ? st.serverUid(sch) : QString();
    if (serverUid_.isEmpty()) {
        serverNote_->setText(i18n("Not connected: connect to a server to edit its channel rules."));
    } else {
        serverNote_->setText(i18n("Server: %1").arg(st.serverName(sch)));
        rules_ = edited_.contains(serverUid_) ? edited_.take(serverUid_) : AntiChannelJoinModule::rules(serverUid_);
    }
    rebuildChannelList();
    channels_->setEnabled(!serverUid_.isEmpty());
    showCurrent();
}

void AntiChannelJoinPage::rebuildChannelList()
{
    showing_ = true;
    channels_->clear();
    if (!serverUid_.isEmpty()) {
        QSet<uint64> listed;
        for (const ChannelInfo& c : Plugin::instance().state().channels(sch_)) {
            auto* it = new QListWidgetItem(channels_);
            it->setData(Qt::UserRole, static_cast<qulonglong>(c.id));
            it->setData(Qt::UserRole + 1, QString(c.depth * 3, QLatin1Char(' ')) + c.name);
            listed.insert(c.id);
        }
        // Rules of channels that no longer exist stay visible (switch them off to remove them).
        QSet<uint64>& orphans = orphans_[serverUid_];
        orphans.clear();
        for (auto r = rules_.cbegin(); r != rules_.cend(); ++r)
            if (!listed.contains(r.key())) {
                auto* it = new QListWidgetItem(channels_);
                it->setData(Qt::UserRole, static_cast<qulonglong>(r.key()));
                it->setData(Qt::UserRole + 1, i18n("(deleted channel #%1)").arg(r.key()));
                orphans.insert(r.key());
            }
    }
    refreshLabels();
    showing_ = false;
}

void AntiChannelJoinPage::selectChannel(uint64 channel)
{
    if (!channel)
        return;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < channels_->count(); ++i)
            if (channels_->item(i)->data(Qt::UserRole).toULongLong() == channel) {
                channels_->setCurrentRow(i);
                return;
            }
        // A channel created after the page was opened: refresh the list (edits are kept) and look again.
        storeCurrent();
        const uint64 keep = current_;
        rebuildChannelList();
        current_ = keep;
    }
}

void AntiChannelJoinPage::storeCurrent()
{
    if (!current_ || serverUid_.isEmpty())
        return;
    GuardRule r = rule_->rule();
    r.enabled = enabled_->isChecked();
    rules_[current_] = r;
    refreshLabels();
}

void AntiChannelJoinPage::showCurrent()
{
    const bool has = current_ != 0;
    const GuardRule r = rules_.value(current_, GuardRule{});
    enabled_->setEnabled(has);
    enabled_->setChecked(has && r.enabled);
    rule_->setRule(sch_, r);
    rule_->setEnabled(has && r.enabled);
}

void AntiChannelJoinPage::refreshLabels()
{
    for (int i = 0; i < channels_->count(); ++i) {
        QListWidgetItem* it = channels_->item(i);
        const GuardRule r = rules_.value(it->data(Qt::UserRole).toULongLong(), GuardRule{});
        const QString name = it->data(Qt::UserRole + 1).toString();
        it->setText(r.enabled ? QStringLiteral("%1  —  %2").arg(name, guardActionName(r.action)) : name);
        it->setToolTip(plainToolTip(it->text().trimmed()));
    }
}

void AntiChannelJoinPage::apply()
{
    if (!serverUid_.isEmpty()) {
        storeCurrent();
        edited_[serverUid_] = rules_;
    }
    const QJsonObject untouched = GuardRule{}.toJson();
    for (auto server = edited_.begin(); server != edited_.end(); ++server) {
        const QSet<uint64> orphans = orphans_.value(server.key());
        QMap<uint64, GuardRule> keep;
        for (auto it = server.value().begin(); it != server.value().end(); ++it) {
            if (!it.value().enabled && orphans.contains(it.key()))
                continue;  // a deleted channel's rule that was switched off: gone
            if (it.value().enabled || it.value().toJson() != untouched)
                keep.insert(it.key(), it.value());
        }
        AntiChannelJoinModule::saveRules(server.key(), keep);
    }
    edited_.clear();
    emit Hub::instance().protectionSettingsChanged();
}

}  // namespace doa
