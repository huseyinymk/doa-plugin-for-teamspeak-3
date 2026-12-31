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

#include "ui/update_window.h"

#include "logic/i18n.h"
#include "plugin_info.h"
#include "ui/dialogs.h"
#include "ui/logo.h"
#include "ui/settings_window.h"

#include <QApplication>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace doa {

UpdateWindow::UpdateWindow(const NewestVersion& newest, const InstallTarget& target, QWidget* parent)
    : QDialog(parent), newest_(newest), installer_(new UpdateInstaller(target, this))
{
    setObjectName(QStringLiteral("doa_update"));
    setWindowTitle(QStringLiteral("DOA Plugin"));
    setAttribute(Qt::WA_DeleteOnClose);
    const int line = fontMetrics().height();

    auto* logo = new QLabel(this);
    logo->setPixmap(logoPixmap(line * 5 / 2));
    auto* title = new QLabel(QStringLiteral("<b>%1</b>").arg(i18n("DOA Plugin %1 is available. You have version %2.").arg(newest.version, QStringLiteral(PLUGIN_VERSION))), this);
    title->setObjectName(QStringLiteral("title"));
    title->setWordWrap(true);
    auto* head = new QHBoxLayout;
    head->addWidget(logo);
    head->addWidget(title, 1);

    auto* notes = new QTextBrowser(this);
    notes->setObjectName(QStringLiteral("notes"));
    notes->setLayoutDirection(Qt::LeftToRight);  // English in every language
    notes->document()->setMarkdown(newest.notes.isEmpty() ? QStringLiteral("[%1](%1)").arg(newest.page) : newest.notes,
                                   QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub) | QTextDocument::MarkdownNoHTML);
    notes->setOpenLinks(false);
    connect(notes, &QTextBrowser::anchorClicked, this, [](const QUrl& url) {
        if (url.scheme() == QLatin1String("https"))  // a "file:" would start a program
            QDesktopServices::openUrl(url);
    });
    notes->setMinimumSize(fontMetrics().averageCharWidth() * 80, line * 5);  // it gives room when the text below grows

    text_ = new QLabel(this);
    text_->setObjectName(QStringLiteral("text"));
    text_->setTextFormat(Qt::PlainText);
    text_->setWordWrap(true);

    skip_ = new QPushButton(i18n("Skip This Version"), this);
    skip_->setObjectName(QStringLiteral("skip"));
    later_ = new QPushButton(this);
    later_->setObjectName(QStringLiteral("later"));
    install_ = new QPushButton(this);
    install_->setObjectName(QStringLiteral("install"));
    connect(skip_, &QPushButton::clicked, this, [this] {
        rememberAboutUpdates(QStringLiteral("skipped"), newest_.version);
        close();
    });
    connect(later_, &QPushButton::clicked, this, &QWidget::close);
    connect(install_, &QPushButton::clicked, this, [this] { next(); });
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(skip_);
    buttons->addStretch();
    buttons->addWidget(later_);
    buttons->addWidget(install_);

    auto* l = new QVBoxLayout(this);
    l->addLayout(head);
    l->addWidget(notes, 1);
    l->addWidget(text_);
    l->addLayout(buttons);
    resize(sizeHint().width(), line * 22);

    if (installedVersion() == newest.version)
        setStep(Step::Installed, QString());
    else
        setStep(Step::Offered, newest.package.address.isEmpty() ? QString() : i18n("TeamSpeak has to restart for the new version. You are asked before it does."));
}

void UpdateWindow::setStep(Step step, const QString& text)
{
    step_ = step;
    const bool byHand = step == Step::Failed || (step == Step::Offered && newest_.package.address.isEmpty());
    text_->setText(step == Step::Installed && text.isEmpty()
                       ? i18n("DOA Plugin %1 is installed. TeamSpeak uses it after a restart, which disconnects you from your servers.").arg(newest_.version)
                       : text);
    text_->setVisible(!text_->text().isEmpty());
    skip_->setVisible(step == Step::Offered);
    later_->setText(step == Step::Working ? i18n("Cancel") : step == Step::Failed ? i18n("Close") : i18n("Later"));
    install_->setText(step == Step::Installed ? i18n("Restart TeamSpeak") : byHand ? i18n("Open Download Page") : i18n("Download and Install"));
    install_->setEnabled(step != Step::Working);
    (step == Step::Installed ? later_ : install_)->setDefault(true);  // Enter never disconnects
}

void UpdateWindow::next()
{
    if (step_ == Step::Installed) {
        if (restartTeamSpeak())
            close();
        else
            setStep(Step::Installed, i18n("TeamSpeak could not be restarted. Close it and open it again."));
    } else if (step_ == Step::Failed || newest_.package.address.isEmpty()) {
        QDesktopServices::openUrl(QUrl(newest_.page));
        close();
    } else {
        setStep(Step::Working, i18n("Downloading and installing…"));
        installer_->start(newest_.version, newest_.package, [this](const QString& error) {
            if (error.isEmpty())
                setStep(Step::Installed, QString());
            else
                setStep(Step::Failed, i18n("DOA Plugin %1 could not be installed: %2").arg(newest_.version, error));
        });
    }
}

void showUpdateWindow(const NewestVersion& newest, bool asked, const InstallTarget& target)
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String("doa_update") && w->isVisible()) {
            if (asked)
                showInFront(w);
            return;
        }
    auto* window = new UpdateWindow(newest, target, mainWindowWidget());
    if (asked)
        return showInFront(window);
    window->setAttribute(Qt::WA_ShowWithoutActivating);
    window->show();
}

}  // namespace doa
