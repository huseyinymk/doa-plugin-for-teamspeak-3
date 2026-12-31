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
#include "modules/tools/offline_message.h"

#include "core/action_queue.h"
#include "core/return_codes.h"
#include "core/server_api.h"
#include "core/server_state.h"
#include "logic/i18n.h"
#include "logic/tools/uid.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <memory>

namespace doa {

QList<MenuItemSpec> OfflineMessageModule::menuItems()
{
    return {
        {PLUGIN_MENU_TYPE_CLIENT, I18N_NOOP("Send Offline Message…"), QString(), false,
         [this](uint64 sch, uint64 client) {
             const ServerState& st = Plugin::instance().state();
             const QString uid = st.uid(sch, static_cast<anyID>(client));
             if (uid.isEmpty()) {  // left between the right click and the menu click: never an empty dialog
                 printToTab(sch, i18n("That client is not on the server any more. DOA Plugin > Tools > Send Offline Message by UID… reaches them by unique ID."));
                 return;
             }
             openDialog(sch, uid, st.nickname(sch, static_cast<anyID>(client)));
         }},
        {PLUGIN_MENU_TYPE_GLOBAL, I18N_NOOP("Send Offline Message by UID…"), I18N_NOOP("Tools"), false,
         [this](uint64 sch, uint64) {
             if (!Plugin::instance().state().connected(sch)) {
                 printToTab(i18n("Connect to a server first."));
                 return;
             }
             openDialog(sch, QString(), QString());
         }},
    };
}

void OfflineMessageModule::openDialog(uint64 sch, const QString& uid, const QString& nickname)
{
    // Non-modal: opened from a TeamSpeak menu callback; closed by closeDoaWindows() at shutdown.
    auto* d = new QDialog(mainWindowWidget());
    d->setObjectName(QStringLiteral("doa_offline_message"));
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->setWindowTitle(nickname.isEmpty() ? i18n("Send Offline Message") : i18n("Send Offline Message to %1").arg(nickname));

    auto* uidEdit = new QLineEdit(uid, d);
    uidEdit->setObjectName(QStringLiteral("uid"));
    uidEdit->setPlaceholderText(i18n("Unique ID, e.g. %1").arg(QStringLiteral("RE9BLVBsdWdpbi1leGFtcGxlLTE=")));
    uidEdit->setReadOnly(!uid.isEmpty());
    auto* subject = new QLineEdit(d);
    subject->setObjectName(QStringLiteral("subject"));
    subject->setMaxLength(kOfflineSubjectMax);
    auto* message = new QPlainTextEdit(d);
    message->setObjectName(QStringLiteral("message"));
    auto* counter = new QLabel(d);
    auto* status = new QLabel(d);
    status->setObjectName(QStringLiteral("status"));
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    auto* send = new QPushButton(i18n("Send"), d);
    send->setObjectName(QStringLiteral("send"));
    send->setDefault(true);
    auto* cancel = new QPushButton(i18n("Cancel"), d);
    cancel->setObjectName(QStringLiteral("cancel"));

    const auto waiting = std::make_shared<bool>(false);  // sent, not answered yet
    const auto update = [=] {
        const int n = message->toPlainText().size();
        counter->setText(QStringLiteral("%1 / %2").arg(n).arg(kOfflineMessageMax));
        send->setEnabled(!*waiting && isValidUid(uidEdit->text()) && !message->toPlainText().trimmed().isEmpty() && n <= kOfflineMessageMax);
    };
    QObject::connect(uidEdit, &QLineEdit::textChanged, d, update);
    QObject::connect(message, &QPlainTextEdit::textChanged, d, update);
    QObject::connect(cancel, &QPushButton::clicked, d, &QDialog::close);
    // the tab may reconnect to another server while the dialog is open: the message is for this one only
    const QString serverUid = Plugin::instance().state().serverUid(sch);
    const QString serverName = Plugin::instance().state().serverName(sch);
    QObject::connect(send, &QPushButton::clicked, d, [=] {
        ServerState& st = Plugin::instance().state();
        if (!st.connected(sch) || st.serverUid(sch) != serverUid) {
            warningBox(d, i18n("Not connected to %1 any more: the message was not sent.").arg(serverName));
            return;  // the text stays in the dialog
        }
        const QString to = uidEdit->text().trimmed();
        IServerApi& api = Plugin::instance().api();
        const QByteArray rc = api.createReturnCode();
        if (const unsigned e = api.offlineMessage(sch, to, subject->text().trimmed(), message->toPlainText(), rc); e != ERROR_ok) {
            warningBox(d, i18n("Could not send the offline message: %1").arg(errorText(e)));
            return;
        }
        *waiting = true;
        status->clear();
        update();
        pending_.insert(QString::fromUtf8(rc), {sch, {nickname.isEmpty() ? to : nickname, d, [=](const QString& why) {
                                                          *waiting = false;
                                                          status->setText(why);
                                                          update();
                                                      }}});
    });
    update();

    auto* form = new QFormLayout;
    form->addRow(i18nc("who the message goes to", "To:"), uidEdit);
    form->addRow(i18n("Subject:"), subject);
    form->addRow(i18n("Message:"), message);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(counter);
    buttons->addStretch(1);
    buttons->addWidget(send);
    buttons->addWidget(cancel);
    auto* l = new QVBoxLayout(d);
    l->addLayout(form, 1);
    l->addWidget(status);
    l->addLayout(buttons);
    d->resize(560, 360);
    d->show();
    (uid.isEmpty() ? static_cast<QWidget*>(uidEdit) : static_cast<QWidget*>(subject))->setFocus();
}

void OfflineMessageModule::onConnectStatusChange(uint64 sch, int status, unsigned)
{
    if (status != STATUS_DISCONNECTED)
        return;
    for (const auto& [tab, sent] : std::as_const(pending_))
        if (tab == sch && sent.dialog)
            sent.refused(i18n("Not connected to the server any more."));
    forgetTab(pending_, sch);  // never answered now
}

void OfflineMessageModule::onServerError(const ServerErrorEvent& ev)
{
    const auto it = pending_.find(ev.returnCode);
    if (it == pending_.end())
        return;
    const auto [sch, sent] = it.value();
    pending_.erase(it);
    const QString result = ev.error == ERROR_ok ? i18n("Offline message sent to %1.").arg(sent.to)
                                                : i18n("Could not send the offline message to %1: %2").arg(sent.to, ev.message);
    if (ev.error != ERROR_ok && sent.dialog) {
        sent.refused(result);
        return;
    }
    printToTab(sch, result);
    if (sent.dialog)
        sent.dialog->close();
}

}  // namespace doa
