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
#include "ui/extra_info_page.h"

#include "logic/i18n.h"
#include "logic/info/info_format.h"
#include "modules/info/extra_info.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

namespace doa {

ExtraInfoPage::ExtraInfoPage(QWidget* parent) : SettingsPage(parent)
{
    auto* intro = new QLabel(i18n("TeamSpeak's info panel gets a \"DOA Plugin Extra Info\" section for the selected "
                                            "server, channel or client. Choose its lines:"),
                             this);
    intro->setWordWrap(true);
    auto* l = new QVBoxLayout(this);
    l->addWidget(intro);
    const auto group = [this, l](const QString& title, const QList<InfoField>& fields) {
        auto* box = new QGroupBox(title, this);
        auto* g = new QGridLayout(box);
        for (int i = 0; i < fields.size(); ++i) {
            auto* c = new QCheckBox(i18n(fields.at(i).label), box);
            c->setObjectName(fields.at(i).key);
            boxes_.insert(fields.at(i).key, c);
            g->addWidget(c, i / 2, i % 2);
        }
        l->addWidget(box);
    };
    group(i18n("Server"), serverFields());
    group(i18n("Channel"), channelFields());
    group(i18n("Client"), clientFields());
    raw_ = new QCheckBox(i18n("Show all raw variables as well (every value TeamSpeak has, by name)"), this);
    raw_->setObjectName(QStringLiteral("raw"));
    l->addWidget(raw_);
    auto* note = new QLabel(i18n("A client's IP is shown only when the server lets you see it."), this);
    note->setWordWrap(true);
    l->addWidget(note);
    l->addStretch(1);
}

void ExtraInfoPage::load()
{
    const QSet<QString> disabled = ExtraInfoModule::disabledFields();
    for (auto it = boxes_.begin(); it != boxes_.end(); ++it)
        it.value()->setChecked(!disabled.contains(it.key()));
    raw_->setChecked(ExtraInfoModule::rawEnabled());
}

void ExtraInfoPage::apply()
{
    QSet<QString> disabled;
    for (auto it = boxes_.begin(); it != boxes_.end(); ++it)
        if (!it.value()->isChecked())
            disabled.insert(it.key());
    ExtraInfoModule::save(disabled, raw_->isChecked());
}

}  // namespace doa
