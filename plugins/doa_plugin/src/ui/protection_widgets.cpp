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
#include "ui/protection_widgets.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>
#include <QTextDocument>
#include <QVBoxLayout>

namespace doa {

uint64 currentServerHandler() { return ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0; }

QString plainToolTip(const QString& text) { return Qt::mightBeRichText(text) ? Qt::convertFromPlainText(text, Qt::WhiteSpaceNormal) : text; }

// ---------------------------------------------------------------- ServerScopeWidget
ServerScopeWidget::ServerScopeWidget(QWidget* parent) : QWidget(parent)
{
    all_ = new QRadioButton(i18n("All servers"), this);
    all_->setObjectName(QStringLiteral("scopeAll"));
    selected_ = new QRadioButton(i18n("Only these servers:"), this);
    selected_->setObjectName(QStringLiteral("scopeSelected"));
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("scopeServers"));
    list_->setMaximumHeight(90);
    connect(selected_, &QRadioButton::toggled, list_, &QWidget::setEnabled);
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->addWidget(all_);
    l->addWidget(selected_);
    l->addWidget(list_);
}

void ServerScopeWidget::setScope(const ServerScope& s)
{
    (s.all ? all_ : selected_)->setChecked(true);
    list_->setEnabled(!s.all);
    list_->clear();
    QStringList seen;
    // Servers currently connected (name + uid), then remembered uids
    uint64* handlers = nullptr;
    if (ts3().getServerConnectionHandlerList && ts3().getServerConnectionHandlerList(&handlers) == ERROR_ok) {
        ServerState& st = Plugin::instance().state();
        for (uint64* p = handlers; *p; ++p) {
            if (!st.connected(*p))
                continue;
            const QString uid = st.serverUid(*p);
            if (uid.isEmpty() || seen.contains(uid))
                continue;
            seen << uid;
            auto* it = new QListWidgetItem(st.serverName(*p), list_);
            it->setData(Qt::UserRole, uid);
            it->setToolTip(plainToolTip(uid));
            it->setCheckState(s.servers.contains(uid) ? Qt::Checked : Qt::Unchecked);
        }
        ts3().freeMemory(handlers);
    }
    for (const QString& uid : s.servers) {
        if (seen.contains(uid))
            continue;
        auto* it = new QListWidgetItem(i18n("%1 (not connected)").arg(uid), list_);
        it->setData(Qt::UserRole, uid);
        it->setCheckState(Qt::Checked);
    }
}

ServerScope ServerScopeWidget::scope() const
{
    ServerScope s;
    s.all = all_->isChecked();
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->checkState() == Qt::Checked)
            s.servers << list_->item(i)->data(Qt::UserRole).toString();
    return s;
}

// ---------------------------------------------------------------- NotifyActionWidget
NotifyActionWidget::NotifyActionWidget(const QString& title, const QString& placeholders, QWidget* parent) : QWidget(parent)
{
    enabled_ = new QCheckBox(title, this);
    enabled_->setObjectName(QStringLiteral("notifyEnabled"));
    kind_ = new QComboBox(this);
    kind_->setObjectName(QStringLiteral("notifyKind"));
    kind_->addItems({i18n("Poke"), i18n("Private message")});
    text_ = new QLineEdit(this);
    text_->setObjectName(QStringLiteral("notifyText"));
    auto* hint = new QLabel(i18n("Placeholders: %1").arg(placeholders), this);
    connect(kind_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int k) {
        if (k == 0)
            full_ = text_->text();
        text_->setMaxLength(k == 0 ? 100 : 1024);  // (cuts the text)
        if (k == 1 && text_->text() == full_.left(100))
            text_->setText(full_);
    });
    auto updateEnabled = [this](bool on) {
        kind_->setEnabled(on);
        text_->setEnabled(on);
    };
    connect(enabled_, &QCheckBox::toggled, this, updateEnabled);
    auto* row = new QHBoxLayout;
    row->addWidget(kind_);
    row->addWidget(text_, 1);
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->addWidget(enabled_);
    l->addLayout(row);
    l->addWidget(hint);
    updateEnabled(false);
}

void NotifyActionWidget::setAction(const NotifyAction& a)
{
    enabled_->setChecked(a.enabled);
    kind_->setCurrentIndex(a.kind == NotifyAction::Poke ? 0 : 1);
    full_.clear();
    text_->setMaxLength(a.kind == NotifyAction::Poke ? 100 : 1024);
    text_->setText(a.text);
    kind_->setEnabled(a.enabled);
    text_->setEnabled(a.enabled);
}

NotifyAction NotifyActionWidget::action() const
{
    return {enabled_->isChecked(), kind_->currentIndex() == 0 ? NotifyAction::Poke : NotifyAction::Message, text_->text()};
}

// ---------------------------------------------------------------- ChannelChecklist
ChannelChecklist::ChannelChecklist(QWidget* parent) : QWidget(parent)
{
    list_ = new QListWidget(this);
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->addWidget(list_);
}

void ChannelChecklist::load(uint64 sch, const QList<uint64>& checked)
{
    sch_ = sch;
    list_->clear();
    const auto add = [this](uint64 id, const QString& text, bool on) {
        auto* it = new QListWidgetItem(text, list_);
        it->setData(Qt::UserRole, static_cast<qulonglong>(id));
        it->setCheckState(on ? Qt::Checked : Qt::Unchecked);
    };
    QList<uint64> gone = checked;
    for (const ChannelInfo& c : Plugin::instance().state().channels(sch)) {
        add(c.id, QString(c.depth * 3, QLatin1Char(' ')) + c.name, checked.contains(c.id));
        gone.removeAll(c.id);
    }
    for (uint64 id : std::as_const(gone))
        add(id, i18n("(deleted channel #%1)").arg(id), true);
}

void ChannelChecklist::channelsRecreated(const QHash<uint64, uint64>& oldToNew)
{
    QList<uint64> ids = checked();
    for (uint64& id : ids)
        id = oldToNew.value(id, id);
    load(sch_, ids);
}

QList<uint64> ChannelChecklist::checked() const
{
    QList<uint64> ids;
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->checkState() == Qt::Checked)
            ids << list_->item(i)->data(Qt::UserRole).toULongLong();
    return ids;
}

// ---------------------------------------------------------------- GuardRuleWidget
GuardRuleWidget::GuardRuleWidget(bool allowMoveTo, QWidget* parent) : QWidget(parent), allowMoveTo_(allowMoveTo)
{
    action_ = new QComboBox(this);
    action_->setObjectName(QStringLiteral("guardAction"));
    for (GuardAction a : {GuardAction::MoveBack, GuardAction::MoveDefault, GuardAction::MoveTo, GuardAction::KickChannel, GuardAction::MuteLocal, GuardAction::WarnOnly})
        if (allowMoveTo || a != GuardAction::MoveTo)
            action_->addItem(guardActionName(a), static_cast<int>(a));
    target_ = new QComboBox(this);
    target_->setObjectName(QStringLiteral("guardTarget"));
    kickReason_ = new QLineEdit(this);
    kickReason_->setObjectName(QStringLiteral("kickReason"));
    kickReason_->setMaxLength(TS3_MAX_SIZE_REASON_MESSAGE);
    message_ = new NotifyActionWidget(i18n("Send a message to the client"), QStringLiteral("{nickname} {channel} {me}"), this);
    escalate_ = new QGroupBox(i18n("Kick from server if they keep coming back"), this);
    escalate_->setObjectName(QStringLiteral("escalate"));
    escalate_->setCheckable(true);
    escalateCount_ = new QSpinBox(escalate_);
    escalateCount_->setObjectName(QStringLiteral("escalateCount"));
    escalateCount_->setRange(1, 50);
    escalateMinutes_ = new QSpinBox(escalate_);
    escalateMinutes_->setObjectName(QStringLiteral("escalateMinutes"));
    escalateMinutes_->setRange(1, 1440);
    escalateMinutes_->setSuffix(i18nc("suffix of a number of minutes", " min"));
    escalateReason_ = new QLineEdit(escalate_);
    escalateReason_->setObjectName(QStringLiteral("escalateReason"));
    escalateReason_->setMaxLength(TS3_MAX_SIZE_REASON_MESSAGE);
    auto* ef = new QFormLayout(escalate_);
    ef->addRow(i18n("More than this many joins:"), escalateCount_);
    ef->addRow(i18n("Within:"), escalateMinutes_);
    ef->addRow(i18n("Kick reason:"), escalateReason_);
    exemptTrusted_ = new QCheckBox(i18n("Trusted List members are exempt"), this);
    exemptTrusted_->setObjectName(QStringLiteral("exemptTrusted"));
    connect(action_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GuardRuleWidget::updateEnabled);
    connect(action_, QOverload<int>::of(&QComboBox::activated), this, [this] {
        base_.unknownAction.clear();  // chosen by the user, also "Warn only" itself: this is the action now
        showUnknownAction();
    });

    auto* form = new QFormLayout;
    form->addRow(i18n("When someone joins:"), action_);
    if (allowMoveTo)
        form->addRow(i18n("Target channel:"), target_);
    else
        target_->hide();  // Stay Away: channel ids differ per server, so there is no fixed target
    form->addRow(i18n("Kick reason:"), kickReason_);
    auto* l = new QVBoxLayout(this);
    l->setContentsMargins(0, 0, 0, 0);
    l->addLayout(form);
    l->addWidget(message_);
    l->addWidget(escalate_);
    l->addWidget(exemptTrusted_);
}

void GuardRuleWidget::setRule(uint64 sch, const GuardRule& r)
{
    base_ = r;
    action_->setCurrentIndex(std::max(0, action_->findData(static_cast<int>(r.action))));
    target_->clear();
    // First entry "no channel" (0): a rule without a target stays without one. A stored target that no longer exists
    // is listed by its id instead of silently becoming the first channel of the tree.
    target_->addItem(i18n("(none chosen: the default channel)"), qulonglong(0));
    if (allowMoveTo_)
        for (const ChannelInfo& c : Plugin::instance().state().channels(sch))
            target_->addItem(QString(c.depth * 3, QLatin1Char(' ')) + c.name, static_cast<qulonglong>(c.id));
    int at = target_->findData(static_cast<qulonglong>(r.targetChannel));
    if (at < 0) {
        target_->addItem(i18n("(deleted channel #%1: the default channel is used)").arg(r.targetChannel), static_cast<qulonglong>(r.targetChannel));
        at = target_->count() - 1;
    }
    target_->setCurrentIndex(at);
    kickReason_->setText(r.kickReason);
    message_->setAction(r.message);
    escalate_->setChecked(r.escalate);
    escalateCount_->setValue(r.escalateCount);
    escalateMinutes_->setValue(r.escalateMinutes);
    escalateReason_->setText(r.escalateReason);
    exemptTrusted_->setChecked(r.exemptTrusted);
    showUnknownAction();
    updateEnabled();
}

void GuardRuleWidget::showUnknownAction()
{
    action_->setToolTip(base_.unknownAction.isEmpty()
                            ? QString()
                            : plainToolTip(i18n("This rule has an action this version of DOA Plugin does not know (\"%1\"). Until you choose "
                                                          "another one, it only warns, and the stored action is kept.")
                                               .arg(base_.unknownAction)));
}

GuardRule GuardRuleWidget::rule() const
{
    GuardRule r = base_;
    r.action = static_cast<GuardAction>(action_->currentData().toInt());
    if (r.action != base_.action)
        r.unknownAction.clear();
    // the combo counts only for "Move to chosen channel"; otherwise the stored target stays as it was
    if (r.action == GuardAction::MoveTo)
        r.targetChannel = target_->currentData().toULongLong();
    r.kickReason = kickReason_->text();
    r.message = message_->action();
    r.escalate = escalate_->isChecked();
    r.escalateCount = escalateCount_->value();
    r.escalateMinutes = escalateMinutes_->value();
    r.escalateReason = escalateReason_->text();
    r.exemptTrusted = exemptTrusted_->isChecked();
    return r;
}

void GuardRuleWidget::updateEnabled()
{
    const auto a = static_cast<GuardAction>(action_->currentData().toInt());
    target_->setEnabled(a == GuardAction::MoveTo);
    kickReason_->setEnabled(a == GuardAction::KickChannel);
}

}  // namespace doa
