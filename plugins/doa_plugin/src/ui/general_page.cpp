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
#include "ui/general_page.h"

#include "core/hub.h"

#include "core/general_settings.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "core/settings_store.h"
#include "logic/i18n.h"
#include "logic/new_version.h"
#include "modules/channels/kick_old_self.h"
#include "modules/settings/moved_links.h"
#include "modules/settings/update_check.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include "plugin_info.h"
#include "ui/dialogs.h"
#include "ui/logo.h"
#include "ui/update_window.h"
#include <QPushButton>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace doa {

GeneralPage::GeneralPage(QWidget* parent) : SettingsPage(parent)
{
    auto* languageBox = new QGroupBox(i18n("Language"), this);
    language_ = new QComboBox(languageBox);
    language_->setObjectName(QStringLiteral("language"));
    language_->addItem(i18n("Automatic (the language of Windows)"), QString());
    for (const Language& l : languages())
        language_->addItem(l.name, l.code);
    auto* languageForm = new QFormLayout(languageBox);
    languageForm->addRow(i18n("Language of DOA Plugin:"), language_);

    auto* floodBox = new QGroupBox(i18n("Mass actions"), this);
    flood_ = new QCheckBox(i18n("Flood Protection"), floodBox);
    flood_->setObjectName(QStringLiteral("floodProtection"));
    flood_->setToolTip(i18n("Send mass-action commands one by one with a delay so the server's anti-flood "
                           "protection is not triggered. Off: everything is sent immediately."));
    interval_ = new QSpinBox(floodBox);
    interval_->setObjectName(QStringLiteral("floodInterval"));
    interval_->setRange(100, 5000);
    interval_->setSingleStep(50);
    interval_->setSuffix(i18n(" ms"));
    connect(flood_, &QCheckBox::toggled, interval_, &QWidget::setEnabled);
    auto* floodForm = new QFormLayout(floodBox);
    floodForm->addRow(flood_);
    floodForm->addRow(i18n("Delay between commands:"), interval_);
    floodForm->addRow(new QLabel(i18n("Only needed if you do not have the anti-flood bypass permission on the server."), floodBox));

    auto* serverBox = new QGroupBox(i18n("This server"), this);
    serverLabel_ = new QLabel(serverBox);
    serverLabel_->setTextFormat(Qt::PlainText);
    banGroup_ = new QComboBox(serverBox);
    banGroup_->setObjectName(QStringLiteral("channelBanGroup"));
    auto* serverForm = new QFormLayout(serverBox);
    serverForm->addRow(serverLabel_);
    serverForm->addRow(i18n("Channel Ban group:"), banGroup_);

    auto* dataBox = new QGroupBox(i18n("Settings data"), this);
    auto* backup = new QPushButton(i18n("Backup Settings…"), dataBox);
    backup->setObjectName(QStringLiteral("backup"));
    auto* restore = new QPushButton(i18n("Restore Settings…"), dataBox);
    restore->setObjectName(QStringLiteral("restore"));
    auto* dataRow = new QHBoxLayout(dataBox);
    dataRow->addWidget(backup);
    dataRow->addWidget(restore);
    dataRow->addStretch();
    connect(backup, &QPushButton::clicked, this, [this] {
        const QString path = askSaveFile(this, i18n("Backup DOA Plugin settings"),
                                         QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/doa-plugin-settings.json"),
                                         QStringLiteral("JSON (*.json)"));
        if (path.isEmpty())
            return;
        const SettingsStore::BackupResult r = Plugin::instance().settings().backupTo(path);
        if (r == SettingsStore::BackupResult::Saved)
            infoBox(this, i18n("Settings saved to %1").arg(path));
        else if (r == SettingsStore::BackupResult::NotWritten)
            warningBox(this, i18n("Could not write %1").arg(path));
        else
            warningBox(this, i18n("DOA Plugin could not read its settings when TeamSpeak started and uses the default settings: no backup was made."));
    });
    connect(restore, &QPushButton::clicked, this, [this] {
        const QString path = askOpenFile(this, i18n("Restore DOA Plugin settings"), QString(), QStringLiteral("JSON (*.json)"));
        if (path.isEmpty())
            return;
        if (!askYesNo(this, i18n("Replace the current DOA Plugin settings with this backup? Settings of servers that are not in the backup stay as they are.")))
            return;
        const SettingsStore::RestoreResult r = Plugin::instance().settings().restoreFrom(path);
        if (r == SettingsStore::RestoreResult::NotABackup) {
            warningBox(this, i18n("This file is not a DOA Plugin settings backup."));
            return;
        }
        // every open page shows the restored values (OK would otherwise write the old ones back), and the
        // modules read their settings again
        SettingsWindow::reloadAllPages();
        emit Hub::instance().protectionSettingsChanged();
        if (r == SettingsStore::RestoreResult::Restored)
            infoBox(this, i18n("Settings restored."));
        else
            warningBox(this, i18n("Settings restored for this session, but they could not be saved (see the DOA Plugin log)."));
        SettingsWindow::languageChanged();  // (the backup may have another one; last: it opens the window again)
    });

    auto* kickBox = new QGroupBox(i18n("Kick Old Self"), this);
    kickMode_ = new QComboBox(kickBox);
    kickMode_->setObjectName(QStringLiteral("kickOldSelfMode"));
    kickMode_->addItem(i18nc("Kick Old Self mode", "Off"), KickOldSelfConfig::Off);
    kickMode_->addItem(i18n("Ask first"), KickOldSelfConfig::Ask);
    kickMode_->addItem(i18nc("Kick Old Self mode", "Automatic"), KickOldSelfConfig::Automatic);
    kickReason_ = new QLineEdit(kickBox);
    kickReason_->setObjectName(QStringLiteral("kickOldSelfReason"));
    kickReason_->setMaxLength(TS3_MAX_SIZE_REASON_MESSAGE);
    auto* kickHelp = new QLabel(i18n("When I connect and another connection with my identity is on the server (a timed-out ghost, another PC), "
                                     "kick it and take back my nickname (TeamSpeak adds a number while the old one is there). "
                                     "Needs the right to kick."),
                                kickBox);
    kickHelp->setWordWrap(true);
    auto* kickForm = new QFormLayout(kickBox);
    kickForm->addRow(kickHelp);
    kickForm->addRow(i18n("Kick my old connection:"), kickMode_);
    kickForm->addRow(i18n("Kick reason:"), kickReason_);

    auto* updateBox = new QGroupBox(i18n("New versions"), this);
    updateCheck_ = new QCheckBox(i18n("Look for a new version once a day"), updateBox);
    updateCheck_->setObjectName(QStringLiteral("updateCheck"));
    updateCheck_->setToolTip(i18n("DOA Plugin asks GitHub for the newest version and shows you what is new in it. It sends only its own name and version. "
                                  "Before that it asks yamakoglu.com, the developer's website, where to look. "
                                  "A new version is downloaded and installed only when you say so."));
    auto* checkNow = new QPushButton(i18n("Check Now"), updateBox);
    checkNow->setObjectName(QStringLiteral("checkNow"));
    auto* answer = new QLabel(updateBox);
    answer->setObjectName(QStringLiteral("updateAnswer"));
    answer->setTextFormat(Qt::PlainText);
    answer->setWordWrap(true);
    connect(checkNow, &QPushButton::clicked, this, [this, checkNow, answer] {
        checkNow->setEnabled(false);
        answer->setText(i18n("Checking…"));
        findLink(this, this, updatesLink(), LinkAsked::ByUser, [this, checkNow, answer](const QString& address, bool) {
            askNewestVersion(this, address, [checkNow, answer](const NewestVersion& newest) {
                checkNow->setEnabled(true);
                if (newest.version.isEmpty()) {
                    answer->setText(i18n("Could not check for a new version: %1").arg(newest.error));
                } else if (isNewerVersion(newest.version, QStringLiteral(PLUGIN_VERSION))) {
                    answer->setText(i18n("DOA Plugin %1 is available. You have version %2.").arg(newest.version, QStringLiteral(PLUGIN_VERSION)));
                    showUpdateWindow(newest, true);
                } else {
                    answer->setText(i18n("DOA Plugin %1 is the newest version.").arg(QStringLiteral(PLUGIN_VERSION)));
                }
            });
        });
    });
    auto* updateRow = new QHBoxLayout;
    updateRow->addWidget(checkNow);
    updateRow->addWidget(answer, 1);
    auto* updateLayout = new QVBoxLayout(updateBox);
    updateLayout->addWidget(updateCheck_);
    updateLayout->addLayout(updateRow);

    auto* aboutBox = new QGroupBox(i18n("About"), this);
    auto* logo = new QLabel(aboutBox);
    logo->setPixmap(logoPixmap(fontMetrics().height() * 3));
    auto* about = new QLabel(i18n("<b>DOA Plugin for TeamSpeak 3 v%1</b><br>"
                                  "Copyright (C) 2026, 2027 %2<br>"
                                  "Licensed under <a href=\"%3\">GNU GPL 3.0</a>")
                                 .arg(QStringLiteral(PLUGIN_VERSION), QString::fromUtf8("Hüseyin Yamakoğlu"), QStringLiteral("https://www.gnu.org/licenses/gpl-3.0.html")),
                             aboutBox);
    about->setObjectName(QStringLiteral("about"));
    about->setWordWrap(true);
    about->setOpenExternalLinks(true);
    auto* site = new QPushButton(siteLogoPixmap(fontMetrics().height() * 5 / 4), QStringLiteral("My Projects"), aboutBox);  // (the page's own name, not translated)
    site->setObjectName(QStringLiteral("site"));
    connect(site, &QPushButton::clicked, this, [] { QDesktopServices::openUrl(QUrl(developerSite())); });
    site->setIconSize(site->icon().actualSize(QSize(1000, 1000)));
    auto* links = new QVBoxLayout;  // all as wide as the widest one
    links->addWidget(site);
    const auto addGithub = [&](const QString& name, const QString& text, const ProjectLink& link) {  // (what is on GitHub, as the icon says)
        auto* button = new QPushButton(text, aboutBox);
        button->setObjectName(name);
        button->setIconSize(site->iconSize());
        connect(button, &QPushButton::clicked, this, [this, button, link] {
            button->setEnabled(false);  // the answer can take three seconds
            openLink(this, link, [button] { button->setEnabled(true); });
        });
        links->addWidget(button);
        github_ << button;
    };
    addGithub(QStringLiteral("sourceCode"), QStringLiteral(PLUGIN_NAME), sourceCodeLink());
    addGithub(QStringLiteral("profile"), QString::fromUtf8("Hüseyin [YMK]"), profileLink());
    auto* linksRow = new QHBoxLayout;
    linksRow->addLayout(links);
    linksRow->addStretch();
    auto* aboutText = new QVBoxLayout;
    aboutText->addWidget(about);
    aboutText->addLayout(linksRow);
    auto* aboutRow = new QHBoxLayout(aboutBox);
    aboutRow->addWidget(logo, 0, Qt::AlignTop);
    aboutRow->addLayout(aboutText, 1);

    auto* root = new QVBoxLayout(this);
    root->addWidget(languageBox);
    root->addWidget(floodBox);
    root->addWidget(kickBox);
    root->addWidget(serverBox);
    root->addWidget(dataBox);
    root->addWidget(updateBox);
    root->addWidget(aboutBox);
    root->addStretch();
}

void GeneralPage::refreshGithubIcons()
{
    for (QPushButton* button : github_) {
        button->ensurePolished();
        button->setIcon(githubIcon(fontMetrics().height() * 5 / 4, button->palette()));
    }
}

void GeneralPage::showEvent(QShowEvent* ev)
{
    refreshGithubIcons();
    SettingsPage::showEvent(ev);
}

void GeneralPage::changeEvent(QEvent* ev)
{
    if (ev->type() == QEvent::PaletteChange || ev->type() == QEvent::StyleChange)
        refreshGithubIcons();  // another theme
    SettingsPage::changeEvent(ev);
}

void GeneralPage::load()
{
    SettingsStore& store = Plugin::instance().settings();
    const GeneralSettings g = GeneralSettings::load(store);
    language_->setCurrentIndex(qMax(0, language_->findData(g.language)));
    flood_->setChecked(g.floodProtection);
    interval_->setValue(g.floodIntervalMs);
    interval_->setEnabled(g.floodProtection);
    updateCheck_->setChecked(g.updateCheck);
    const KickOldSelfConfig k = KickOldSelfConfig::load();
    kickMode_->setCurrentIndex(qMax(0, kickMode_->findData(k.mode)));
    kickReason_->setText(k.reason);

    banGroup_->clear();
    const uint64 sch = ts3().getCurrentServerConnectionHandlerID ? ts3().getCurrentServerConnectionHandlerID() : 0;
    ServerState& state = Plugin::instance().state();
    if (!state.connected(sch)) {
        serverUid_.clear();
        serverLabel_->setText(i18n("Not connected. Connect to a server to edit these options."));
        banGroup_->setEnabled(false);
        return;
    }
    serverUid_ = state.serverUid(sch);
    serverLabel_->setText(i18n("Server: %1").arg(state.serverName(sch)));
    banGroup_->setEnabled(true);
    banGroup_->addItem(i18n("(not set)"), 0);
    const uint64 current = GeneralSettings::channelBanGroup(store, serverUid_);
    for (const GroupInfo& g2 : state.channelGroups(sch)) {
        if (g2.type != 1)
            continue;  // regular groups only
        banGroup_->addItem(QStringLiteral("%1 (%2)").arg(g2.name, QString::number(g2.id)), static_cast<qulonglong>(g2.id));
        if (g2.id == current)
            banGroup_->setCurrentIndex(banGroup_->count() - 1);
    }
    if (current && banGroup_->currentData().toULongLong() != current) {
        // the stored group is not in TeamSpeak's list (not sent yet, or deleted): keep it unless changed here
        banGroup_->addItem(i18n("Group %1 (not loaded)").arg(current), static_cast<qulonglong>(current));
        banGroup_->setCurrentIndex(banGroup_->count() - 1);
    }
}

void GeneralPage::apply()
{
    SettingsStore& store = Plugin::instance().settings();
    GeneralSettings g = GeneralSettings::load(store);
    g.floodProtection = flood_->isChecked();
    g.floodIntervalMs = interval_->value();
    g.updateCheck = updateCheck_->isChecked();
    g.language = language_->currentData().toString();
    g.save(store);
    SettingsWindow::languageChanged();
    KickOldSelfConfig k;
    k.mode = static_cast<KickOldSelfConfig::Mode>(kickMode_->currentData().toInt());
    k.reason = kickReason_->text().trimmed().isEmpty() ? KickOldSelfConfig().reason : kickReason_->text().trimmed();
    k.save();
    if (!serverUid_.isEmpty() && banGroup_->isEnabled())
        GeneralSettings::setChannelBanGroup(store, serverUid_, banGroup_->currentData().toULongLong());
}

}  // namespace doa
