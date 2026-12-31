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
#include "ui/client_notes_window.h"

#include "core/plugin.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "modules/tools/client_database.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>

namespace doa {

namespace {
QHash<QString, QPointer<ClientNotesWindow>> g_windows;  // one per client: opening another never drops typed text
}

void ClientNotesWindow::open(uint64 sch, anyID client)
{
    const ClientInfo c = Plugin::instance().state().client(sch, client);
    if (c.uid.isEmpty()) {
        printToTab(sch, i18n("That client is not known (left the server?)."));
        return;
    }
    openUid(c.uid, c.nickname);
}

void ClientNotesWindow::openUid(const QString& uid, const QString& nickname)
{
    ClientDb* db = ClientDatabaseModule::db();
    if (!db) {
        printToTab(i18n("The client database could not be opened (see the DOA Plugin log)."));
        return;
    }
    for (auto it = g_windows.begin(); it != g_windows.end();)
        it = it.value().isNull() ? g_windows.erase(it) : std::next(it);
    QPointer<ClientNotesWindow>& w = g_windows[uid];
    if (!w) {
        bool ok = false;
        const ClientNote saved = db->noteAndTags(uid, &ok);
        if (!ok) {  // an empty window would be saved over the note that is there
            printToTab(i18n("The note of %1 could not be read (see the DOA Plugin log).").arg(nickname));
            return;
        }
        w = new ClientNotesWindow(uid, nickname, saved, mainWindowWidget());
    }
    showInFront(w);
}

ClientNotesWindow::ClientNotesWindow(const QString& uid, const QString& nickname, const ClientNote& saved, QWidget* parent) : QWidget(parent, Qt::Window), uid_(uid)
{
    setObjectName(QStringLiteral("doa_client_notes"));
    setWindowTitle(i18n("DOA Plugin: Client Notes - %1").arg(nickname));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* who = new QLabel(QStringLiteral("%1 (%2)").arg(nickname, uid), this);
    who->setTextFormat(Qt::PlainText);  // a nickname like "<b>x" is no markup
    who->setTextInteractionFlags(Qt::TextSelectableByMouse);
    note_ = new QPlainTextEdit(this);
    note_->setObjectName(QStringLiteral("note"));
    note_->setPlaceholderText(i18n("Anything you want to remember about this client. The first line shows in the info panel."));
    tags_ = new QLineEdit(this);
    tags_->setObjectName(QStringLiteral("tags"));
    tags_->setPlaceholderText(i18n("comma separated, e.g. friend, admin"));
    note_->setPlainText(saved.note);
    tags_->setText(saved.tags.join(QStringLiteral(", ")));
    auto* saveBtn = new QPushButton(i18n("Save"), this);
    saveBtn->setObjectName(QStringLiteral("save"));
    auto* cancel = new QPushButton(i18n("Cancel"), this);
    cancel->setObjectName(QStringLiteral("cancel"));
    connect(saveBtn, &QPushButton::clicked, this, &ClientNotesWindow::save);
    connect(cancel, &QPushButton::clicked, this, &QWidget::close);

    auto* form = new QFormLayout;
    form->addRow(i18n("Client:"), who);
    form->addRow(i18n("Note:"), note_);
    form->addRow(i18n("Tags:"), tags_);
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(saveBtn);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(this);
    l->addLayout(form, 1);
    l->addLayout(buttons);
    sizeToScreen(this, 0.3, 0.3);
}

void ClientNotesWindow::save()
{
    ClientDb* db = ClientDatabaseModule::db();
    if (!db || !db->setNote(uid_, note_->toPlainText(), tags_->text().split(QLatin1Char(',')))) {
        // e.g. another program holds the database: what was typed stays here
        warningBox(this, i18n("The note could not be saved (see the DOA Plugin log). It stays in this window: try Save again in a moment."));
        return;
    }
    close();
}

}  // namespace doa
