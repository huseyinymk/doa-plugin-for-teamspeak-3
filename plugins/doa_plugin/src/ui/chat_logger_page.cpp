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
#include "ui/chat_logger_page.h"

#include "logic/i18n.h"
#include "modules/tools/chat_logger.h"
#include "ui/chat_log_window.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace doa {

ChatLoggerPage::ChatLoggerPage(QWidget* parent) : SettingsPage(parent)
{
    enabled_ = new QCheckBox(i18n("Keep a log of server, channel and private messages and pokes"), this);
    enabled_->setObjectName(QStringLiteral("enabled"));
    logOwn_ = new QCheckBox(i18n("Also log the messages I send"), this);
    logOwn_->setObjectName(QStringLiteral("logOwn"));
    maxRows_ = new QSpinBox(this);
    maxRows_->setObjectName(QStringLiteral("maxRows"));
    maxRows_->setRange(0, 100000);
    maxRows_->setSuffix(i18n(" thousand messages"));
    maxRows_->setSpecialValueText(i18n("Unlimited"));
    maxDays_ = new QSpinBox(this);
    maxDays_->setObjectName(QStringLiteral("maxDays"));
    maxDays_->setRange(0, 3650);
    maxDays_->setSuffix(i18n(" days"));
    maxDays_->setSpecialValueText(i18nc("delete old messages: never", "Never"));
    auto* scopeBox = new QGroupBox(i18nc("group title: the servers to keep a chat log on", "Log on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    stats_ = new QLabel(this);
    stats_->setObjectName(QStringLiteral("stats"));
    stats_->setWordWrap(true);
    auto* open = new QPushButton(i18n("Open Chat Log…"), this);
    open->setObjectName(QStringLiteral("openLog"));
    connect(open, &QPushButton::clicked, this, [] { ChatLogWindow::open(); });

    auto* form = new QFormLayout;
    form->addRow(i18n("Keep at most:"), maxRows_);
    form->addRow(i18n("Delete messages older than:"), maxDays_);
    auto* l = new QVBoxLayout(this);
    l->addWidget(enabled_);
    l->addWidget(logOwn_);
    l->addLayout(form);
    l->addWidget(scopeBox);
    auto* privacy = new QLabel(i18n("The log stays on this computer (doa-plugin/chatlog.db); nothing is sent anywhere."), this);
    privacy->setWordWrap(true);  // long texts must not widen the settings window
    l->addWidget(privacy);
    l->addWidget(stats_);
    l->addWidget(open, 0, Qt::AlignLeft);
    l->addStretch(1);
}

void ChatLoggerPage::load()
{
    const ChatLogConfig c = ChatLogConfig::load();
    enabled_->setChecked(c.enabled);
    logOwn_->setChecked(c.logOwn);
    maxRows_->setValue(static_cast<int>(c.maxRows / 1000));
    maxDays_->setValue(c.maxDays);
    scope_->setScope(c.scope);
    ChatLogDb* db = ChatLoggerModule::db();
    if (!db) {
        stats_->setText(i18n("The chat log could not be opened (see the DOA Plugin log)."));
        return;
    }
    const QString stats = !db->hasFts()         ? i18n("Stored messages: %1; text search: plain.")
                          : db->indexComplete() ? i18n("Stored messages: %1; text search: full-text index.")
                                                : i18n("Stored messages: %1; text search: full-text index (still adding older messages).");
    stats_->setText(stats.arg(db->count()));
}

void ChatLoggerPage::apply()
{
    ChatLogConfig c;
    c.enabled = enabled_->isChecked();
    c.logOwn = logOwn_->isChecked();
    c.maxRows = static_cast<qint64>(maxRows_->value()) * 1000;
    c.maxDays = maxDays_->value();
    c.scope = scope_->scope();
    c.save();
    ChatLoggerModule::settingsChanged();
}

}  // namespace doa
