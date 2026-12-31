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
#include "ui/recording_alert_page.h"

#include "logic/i18n.h"
#include "modules/notify/recording_alert.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QRadioButton>
#include <QVBoxLayout>

namespace doa {

RecordingAlertPage::RecordingAlertPage(QWidget* parent) : SettingsPage(parent)
{
    const auto check = [this](const char* name, const QString& text) {
        auto* c = new QCheckBox(text, this);
        c->setObjectName(QLatin1String(name));
        return c;
    };
    enabled_ = check("enabled", i18n("Tell me when someone starts recording"));
    enabled_->setToolTip(i18n("The announcements: chat line, sound, Windows notification and the message to the recorder. Muting the "
                                        "microphone (below) works without them."));
    auto* who = new QGroupBox(i18n("Whose recording I am told about"), this);
    myChannel_ = new QRadioButton(i18n("Only clients in my channel"), who);
    myChannel_->setObjectName(QStringLiteral("scopeChannel"));
    wholeServer_ = new QRadioButton(i18n("Everyone on the server"), who);
    wholeServer_->setObjectName(QStringLiteral("scopeServer"));
    auto* whoLayout = new QVBoxLayout(who);
    whoLayout->addWidget(myChannel_);
    whoLayout->addWidget(wholeServer_);
    auto* scopeBox = new QGroupBox(i18n("Active on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    chatLine_ = check("chatLine", i18n("Write a line in the chat"));
    sound_ = check("sound", i18n("Play a sound"));
    tray_ = check("tray", i18n("Show a Windows notification"));
    notify_ = new NotifyActionWidget(i18n("Tell the recorder (at most once a minute)"), QStringLiteral("{nickname} {me}"), this);
    muteMic_ = check("muteMic", i18n("Mute my microphone while someone in my channel records"));
    muteMic_->setToolTip(i18n("Works on its own, also when \"Tell me when someone starts recording\" is off. Unmuted again when the "
                                        "recording stops. If you unmute it yourself, it stays on until another recorder comes."));
    auto* micNote = new QLabel(i18n("The microphone rule works with or without the announcements above."), this);
    micNote->setObjectName(QStringLiteral("muteNote"));
    micNote->setWordWrap(true);
    notifyStop_ = check("notifyStop", i18n("Also tell me when the recording stops"));
    exemptTrusted_ = check("exemptTrusted", i18n("Ignore clients on the Trusted List"));

    auto* l = new QVBoxLayout(this);
    l->addWidget(enabled_);
    l->addWidget(who);
    l->addWidget(scopeBox);
    l->addWidget(chatLine_);
    l->addWidget(sound_);
    l->addWidget(tray_);
    l->addWidget(notify_);
    l->addWidget(notifyStop_);
    l->addWidget(muteMic_);
    l->addWidget(micNote);
    l->addWidget(exemptTrusted_);
    l->addStretch(1);
}

void RecordingAlertPage::load()
{
    const RecordingConfig c = RecordingConfig::load();
    enabled_->setChecked(c.enabled);
    (c.wholeServer ? wholeServer_ : myChannel_)->setChecked(true);
    scope_->setScope(c.scope);
    chatLine_->setChecked(c.chatLine);
    sound_->setChecked(c.sound);
    tray_->setChecked(c.tray);
    notify_->setAction(c.notifyRecorder);
    muteMic_->setChecked(c.muteMic);
    notifyStop_->setChecked(c.notifyStop);
    exemptTrusted_->setChecked(c.exemptTrusted);
}

void RecordingAlertPage::apply()
{
    RecordingConfig c;
    c.enabled = enabled_->isChecked();
    c.wholeServer = wholeServer_->isChecked();
    c.scope = scope_->scope();
    c.chatLine = chatLine_->isChecked();
    c.sound = sound_->isChecked();
    c.tray = tray_->isChecked();
    c.notifyRecorder = notify_->action();
    c.muteMic = muteMic_->isChecked();
    c.notifyStop = notifyStop_->isChecked();
    c.exemptTrusted = exemptTrusted_->isChecked();
    c.save();
}

}  // namespace doa
