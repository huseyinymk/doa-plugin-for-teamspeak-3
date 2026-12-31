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
#include "ui/away_page.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/away/away_module.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace doa {

AwayPage::AwayPage(QWidget* parent) : SettingsPage(parent)
{
    const auto check = [this](const char* name, const QString& text) {
        auto* c = new QCheckBox(text, this);
        c->setObjectName(QLatin1String(name));
        return c;
    };
    const auto line = [this](const char* name) {
        auto* e = new QLineEdit(this);
        e->setObjectName(QLatin1String(name));
        return e;
    };
    const auto wrapped = [this](const QString& text) {
        auto* label = new QLabel(text, this);
        label->setWordWrap(true);  // long texts must not widen the settings window
        return label;
    };

    // --- Away
    auto* awayBox = new QGroupBox(i18n("Away"), this);
    autoAway_ = check("autoAway", i18n("Go away automatically when I do not use the keyboard or mouse for"));
    idleMinutes_ = new QSpinBox(this);
    idleMinutes_->setObjectName(QStringLiteral("idleMinutes"));
    idleMinutes_->setRange(1, 600);
    idleMinutes_->setSuffix(i18n(" min"));
    onLock_ = check("onLock", i18n("Go away when Windows is locked"));
    message_ = line("message");
    message_->setMaxLength(80);
    message_->setPlaceholderText(i18n("{time} = since when, {duration} = how long"));
    muteMic_ = check("muteMic", i18n("Mute my microphone"));
    muteSpeakers_ = check("muteSpeakers", i18n("Mute my speakers"));
    moveToAfk_ = check("moveToAfk", i18n("Move me to the AFK channel:"));
    afkChannel_ = new QComboBox(this);
    afkChannel_->setObjectName(QStringLiteral("afkChannel"));
    afkServer_ = new QLabel(this);
    afkServer_->setObjectName(QStringLiteral("afkServer"));
    afkServer_->setTextFormat(Qt::PlainText);  // a server name like "<b>x" is no markup
    afkServer_->setWordWrap(true);
    returnToChannel_ = check("returnToChannel", i18n("Return to my previous channel when I come back"));
    auto* scopeBox = new QGroupBox(i18n("Active on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    auto* idleRow = new QHBoxLayout;
    idleRow->addWidget(autoAway_);
    idleRow->addWidget(idleMinutes_);
    idleRow->addStretch(1);
    auto* afkRow = new QHBoxLayout;
    afkRow->addWidget(moveToAfk_);
    afkRow->addWidget(afkChannel_, 1);
    auto* msgRow = new QFormLayout;
    msgRow->addRow(i18n("Away message:"), message_);
    auto* a = new QVBoxLayout(awayBox);
    a->addLayout(idleRow);
    a->addWidget(onLock_);
    a->addLayout(msgRow);
    a->addWidget(muteMic_);
    a->addWidget(muteSpeakers_);
    a->addLayout(afkRow);
    a->addWidget(afkServer_);
    a->addWidget(returnToChannel_);
    a->addWidget(scopeBox);
    a->addWidget(wrapped(i18n("Top menu \"Set Away / Back\" (or its hotkey) turns away on and off by hand. Coming back undoes only what "
                              "DOA Plugin changed; an away message you write yourself meanwhile stays.")));

    // --- Auto Reply
    auto* replyBox = new QGroupBox(i18n("Auto Reply"), this);
    replyEnabled_ = check("replyEnabled", i18n("Answer automatically (with a private message) to:"));
    replyPrivate_ = check("replyPrivate", i18n("Private messages"));
    replyPokes_ = check("replyPokes", i18n("Pokes"));
    modeAway_ = new QRadioButton(i18n("Only while I am away"), this);
    modeAway_->setObjectName(QStringLiteral("modeAway"));
    modeAlways_ = new QRadioButton(i18n("Always (the second text while I am not away)"), this);
    modeAlways_->setObjectName(QStringLiteral("modeAlways"));
    awayText_ = line("awayText");
    normalText_ = line("normalText");
    for (QLineEdit* e : {awayText_, normalText_})
        e->setPlaceholderText(QStringLiteral("{nickname}, {time}, {duration}"));
    oncePerAway_ = check("oncePerAway", i18n("Answer each person only once while I am away"));
    exemptTrusted_ = check("exemptTrusted", i18n("Do not answer clients on the Trusted List"));
    auto* kinds = new QHBoxLayout;
    kinds->addWidget(replyPrivate_);
    kinds->addWidget(replyPokes_);
    kinds->addStretch(1);
    auto* texts = new QFormLayout;
    texts->addRow(i18n("While away:"), awayText_);
    texts->addRow(i18n("Otherwise:"), normalText_);
    auto* r = new QVBoxLayout(replyBox);
    r->addWidget(replyEnabled_);
    r->addLayout(kinds);
    r->addWidget(modeAway_);
    r->addWidget(modeAlways_);
    r->addLayout(texts);
    r->addWidget(oncePerAway_);
    r->addWidget(exemptTrusted_);
    r->addWidget(wrapped(i18n("Each person gets at most one answer per 30 seconds; my own tabs and ServerQuery clients never get one.")));

    auto* l = new QVBoxLayout(this);
    l->addWidget(awayBox);
    l->addWidget(replyBox);
    l->addStretch(1);
}

void AwayPage::load()
{
    const AwayConfig a = AwayModule::loadAway();
    autoAway_->setChecked(a.autoAway);
    idleMinutes_->setValue(a.idleMinutes);
    onLock_->setChecked(a.onLock);
    message_->setText(a.message);
    muteMic_->setChecked(a.muteMic);
    muteSpeakers_->setChecked(a.muteSpeakers);
    moveToAfk_->setChecked(a.moveToAfk);
    returnToChannel_->setChecked(a.returnToChannel);
    scope_->setScope(a.scope);
    // AFK channel of the server in the current tab
    ServerState& st = Plugin::instance().state();
    sch_ = currentServerHandler();
    if (st.connected(sch_)) {
        serverUid_ = st.serverUid(sch_);
        fillAfkChannels(AwayModule::afkChannel(serverUid_));
        afkServer_->setText(i18n("The AFK channel is set per server; this one is for %1.").arg(st.serverName(sch_)));
        afkChannel_->setEnabled(true);
    } else {
        serverUid_.clear();
        afkChannel_->clear();
        afkChannel_->addItem(i18n("(connect to a server to choose its AFK channel)"), 0);
        afkChannel_->setEnabled(false);
        afkServer_->clear();
    }
    afkShown_ = afkChannel_->currentData().toULongLong();

    const AutoReplyConfig r = AwayModule::loadReply();
    replyEnabled_->setChecked(r.enabled);
    replyPrivate_->setChecked(r.privateMsgs);
    replyPokes_->setChecked(r.pokes);
    (r.onlyWhileAway ? modeAway_ : modeAlways_)->setChecked(true);
    awayText_->setText(r.awayText);
    normalText_->setText(r.normalText);
    oncePerAway_->setChecked(r.oncePerAway);
    exemptTrusted_->setChecked(r.exemptTrusted);
}

// The channels of the server the page was opened on. A chosen channel that does not exist any more is listed by its id
// (Undo Delete All Channels may bring it back): OK must not silently take it out.
void AwayPage::fillAfkChannels(uint64 current)
{
    afkChannel_->clear();
    afkChannel_->addItem(i18nc("no AFK channel chosen", "(none)"), 0);
    int at = 0;
    for (const ChannelInfo& c : Plugin::instance().state().channels(sch_)) {
        afkChannel_->addItem(QString(c.depth * 2, QLatin1Char(' ')) + c.name, static_cast<qulonglong>(c.id));
        if (c.id == current)
            at = afkChannel_->count() - 1;
    }
    if (current && !at) {
        afkChannel_->addItem(i18n("(deleted channel #%1)").arg(current), static_cast<qulonglong>(current));
        at = afkChannel_->count() - 1;
    }
    afkChannel_->setCurrentIndex(at);
}

void AwayPage::channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew)
{
    if (serverUid_.isEmpty() || serverUid != serverUid_)
        return;
    const uint64 chosen = afkChannel_->currentData().toULongLong();
    fillAfkChannels(oldToNew.value(chosen, chosen));
}

void AwayPage::apply()
{
    AwayConfig a;
    a.autoAway = autoAway_->isChecked();
    a.idleMinutes = idleMinutes_->value();
    a.onLock = onLock_->isChecked();
    a.message = message_->text();
    a.muteMic = muteMic_->isChecked();
    a.muteSpeakers = muteSpeakers_->isChecked();
    a.moveToAfk = moveToAfk_->isChecked();
    a.returnToChannel = returnToChannel_->isChecked();
    a.scope = scope_->scope();
    AutoReplyConfig r;
    r.enabled = replyEnabled_->isChecked();
    r.privateMsgs = replyPrivate_->isChecked();
    r.pokes = replyPokes_->isChecked();
    r.onlyWhileAway = modeAway_->isChecked();
    r.awayText = awayText_->text();
    r.normalText = normalText_->text();
    r.oncePerAway = oncePerAway_->isChecked();
    r.exemptTrusted = exemptTrusted_->isChecked();
    if (const uint64 chosen = afkChannel_->currentData().toULongLong(); !serverUid_.isEmpty() && chosen != afkShown_) {
        AwayModule::setAfkChannel(serverUid_, chosen);
        afkShown_ = chosen;
    }
    AwayModule::save(a, r);
}

}  // namespace doa
