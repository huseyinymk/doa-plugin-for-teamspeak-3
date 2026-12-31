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
#include "ui/notifier_page.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/backup/backup_queue.h"
#include "logic/i18n.h"
#include "modules/protection/notifier.h"
#include "ui/dialogs.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace doa {

namespace {
QCheckBox* box(QWidget* parent, const char* name, const QString& text)
{
    auto* c = new QCheckBox(text, parent);
    c->setObjectName(QLatin1String(name));
    return c;
}
}  // namespace

NotifierRule NotifierPage::noRule()
{
    NotifierRule r;
    r.enabled = false;
    return r;
}

NotifierPage::NotifierPage(QWidget* parent) : SettingsPage(parent)
{
    instance_ = this;
    serverNote_ = new QLabel(this);
    serverNote_->setTextFormat(Qt::PlainText);
    serverNote_->setWordWrap(true);
    channels_ = new QListWidget(this);
    channels_->setObjectName(QStringLiteral("channels"));
    channels_->setMinimumWidth(240);

    enabled_ = box(this, "ruleEnabled", i18n("Notify me about this channel"));
    editor_ = new QWidget(this);
    chat_ = box(editor_, "chat", i18n("Note in the chat"));
    sound_ = box(editor_, "sound", i18n("Play a sound"));
    soundFile_ = new QLineEdit(editor_);
    soundFile_->setObjectName(QStringLiteral("soundFile"));
    soundFile_->setPlaceholderText(i18n("TeamSpeak's default sound"));
    browse_ = new QPushButton(i18n("Browse…"), editor_);
    browse_->setObjectName(QStringLiteral("browseSound"));
    testSound_ = new QPushButton(i18nc("button: play the chosen sound", "Test"), editor_);
    testSound_->setObjectName(QStringLiteral("testSound"));
    windows_ = box(editor_, "windows", i18n("Windows notification"));
    onLeave_ = box(editor_, "onLeave", i18n("Also when someone leaves"));
    skipWhenIn_ = box(editor_, "skipWhenInChannel", i18n("Not while I am in this channel"));
    exemptTrusted_ = box(editor_, "exemptTrusted", i18n("Not for clients on the Trusted List"));
    message_ = new NotifyActionWidget(i18n("Send a message to the client who joins"), QStringLiteral("{nickname} {channel} {me}"), editor_);
    message_->setObjectName(QStringLiteral("messageJoiner"));

    auto* soundRow = new QHBoxLayout;
    soundRow->addWidget(sound_);
    soundRow->addWidget(soundFile_, 1);
    soundRow->addWidget(browse_);
    soundRow->addWidget(testSound_);
    auto* el = new QVBoxLayout(editor_);
    el->setContentsMargins(0, 0, 0, 0);
    el->addWidget(chat_);
    el->addLayout(soundRow);
    el->addWidget(windows_);
    el->addWidget(onLeave_);
    el->addWidget(skipWhenIn_);
    el->addWidget(exemptTrusted_);
    el->addWidget(message_);
    el->addStretch(1);

    auto* right = new QVBoxLayout;
    right->addWidget(enabled_);
    right->addWidget(editor_, 1);
    auto* row = new QHBoxLayout;
    row->addWidget(channels_, 2);
    row->addLayout(right, 3);
    auto* note = new QLabel(i18n("You are never notified about yourself. For the same client, a channel reports at most one join and "
                                           "one leave per minute."),
                            this);
    note->setWordWrap(true);
    auto* l = new QVBoxLayout(this);
    l->addWidget(serverNote_);
    l->addLayout(row, 1);
    l->addWidget(note);

    connect(channels_, &QListWidget::currentRowChanged, this, [this](int r) {
        if (showing_)
            return;
        storeCurrent();
        current_ = r >= 0 ? channels_->item(r)->data(Qt::UserRole).toULongLong() : 0;
        showCurrent();
    });
    connect(enabled_, &QCheckBox::toggled, this, &NotifierPage::updateEnabled);
    connect(sound_, &QCheckBox::toggled, this, &NotifierPage::updateEnabled);
    connect(browse_, &QPushButton::clicked, this, [this] {
        const QString f = askOpenFile(this, i18n("Choose a sound"), soundFile_->text(), QStringLiteral("%1 (*.wav)").arg(i18n("Wave files")));
        if (!f.isEmpty())
            soundFile_->setText(QDir::toNativeSeparators(f));
    });
    connect(testSound_, &QPushButton::clicked, this, [this] { NotifierModule::playSound(sch_, soundFile_->text().trimmed(), true); });
}

NotifierPage::~NotifierPage()
{
    if (instance_ == this)
        instance_ = nullptr;
}

void NotifierPage::openFor(uint64 sch, uint64 channel)
{
    pendingSch_ = sch;
    pendingChannel_ = channel;
    SettingsWindow::showPage(QStringLiteral("notifier"));  // a new page picks up the pending channel in load()
    if (instance_ && pendingChannel_) {
        if (instance_->sch_ != sch || instance_->serverUid_ != Plugin::instance().state().serverUid(sch))
            instance_->loadServer(sch);
        instance_->selectChannel(channel);
        pendingSch_ = pendingChannel_ = 0;
    }
}

void NotifierPage::reload()
{
    edited_.clear();  // unapplied edits belong to the settings before the restore
    orphans_.clear();
    serverUid_.clear();
    load();
}

void NotifierPage::channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    if (const auto it = edited_.find(serverUid); it != edited_.end())
        it.value() = remapKeys(it.value(), oldToNew);
    if (serverUid != serverUid_)
        return;
    storeCurrent();
    rules_ = remapKeys(rules_, oldToNew);
    const uint64 shown = oldToNew.value(current_, current_);
    current_ = 0;
    rebuildChannelList();
    selectChannel(shown);
    showCurrent();
}

void NotifierPage::load()
{
    loadServer(pendingSch_ ? pendingSch_ : currentServerHandler());
    selectChannel(pendingChannel_);
    pendingSch_ = pendingChannel_ = 0;
}

void NotifierPage::loadServer(uint64 sch)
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
        serverNote_->setText(i18n("Not connected: connect to a server to edit its channel notifications."));
    } else {
        serverNote_->setText(i18n("Server: %1").arg(st.serverName(sch)));
        rules_ = edited_.contains(serverUid_) ? edited_.take(serverUid_) : NotifierModule::rules(serverUid_);
    }
    rebuildChannelList();
    channels_->setEnabled(!serverUid_.isEmpty());
    showCurrent();
}

void NotifierPage::rebuildChannelList()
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

void NotifierPage::selectChannel(uint64 channel)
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

void NotifierPage::storeCurrent()
{
    if (!current_ || serverUid_.isEmpty())
        return;
    NotifierRule r = rules_.value(current_, noRule());
    r.enabled = enabled_->isChecked();
    r.chat = chat_->isChecked();
    r.sound = sound_->isChecked();
    r.soundFile = soundFile_->text().trimmed();
    r.windows = windows_->isChecked();
    r.onLeave = onLeave_->isChecked();
    r.skipWhenInChannel = skipWhenIn_->isChecked();
    r.exemptTrusted = exemptTrusted_->isChecked();
    r.messageJoiner = message_->action();
    rules_[current_] = r;
    refreshLabels();
}

void NotifierPage::showCurrent()
{
    const NotifierRule r = rules_.value(current_, noRule());
    enabled_->setEnabled(current_ != 0);
    enabled_->setChecked(current_ != 0 && r.enabled);
    chat_->setChecked(r.chat);
    sound_->setChecked(r.sound);
    soundFile_->setText(r.soundFile);
    windows_->setChecked(r.windows);
    onLeave_->setChecked(r.onLeave);
    skipWhenIn_->setChecked(r.skipWhenInChannel);
    exemptTrusted_->setChecked(r.exemptTrusted);
    message_->setAction(r.messageJoiner);
    updateEnabled();
}

void NotifierPage::updateEnabled()
{
    const bool on = current_ != 0 && enabled_->isChecked();
    editor_->setEnabled(on);
    soundFile_->setEnabled(on && sound_->isChecked());
    browse_->setEnabled(on && sound_->isChecked());
    testSound_->setEnabled(on && sound_->isChecked());
}

void NotifierPage::refreshLabels()
{
    for (int i = 0; i < channels_->count(); ++i) {
        QListWidgetItem* it = channels_->item(i);
        const NotifierRule r = rules_.value(it->data(Qt::UserRole).toULongLong(), noRule());
        const QString name = it->data(Qt::UserRole + 1).toString();
        it->setText(r.enabled ? QStringLiteral("%1  —  %2").arg(name, r.onLeave ? i18n("join + leave") : i18nc("notification rule: when someone joins", "join")) : name);
        it->setToolTip(plainToolTip(it->text().trimmed()));
    }
}

void NotifierPage::apply()
{
    if (!serverUid_.isEmpty()) {
        storeCurrent();
        edited_[serverUid_] = rules_;
    }
    const QJsonObject off = noRule().toJson();
    for (auto server = edited_.begin(); server != edited_.end(); ++server) {
        const QSet<uint64> orphans = orphans_.value(server.key());
        QMap<uint64, NotifierRule> keep;
        for (auto it = server.value().begin(); it != server.value().end(); ++it) {
            if (!it.value().enabled && orphans.contains(it.key()))
                continue;  // a deleted channel's rule that was switched off: gone
            if (it.value().enabled || it.value().toJson() != off)
                keep.insert(it.key(), it.value());
        }
        NotifierModule::saveRules(server.key(), keep);
    }
    edited_.clear();
}

}  // namespace doa
