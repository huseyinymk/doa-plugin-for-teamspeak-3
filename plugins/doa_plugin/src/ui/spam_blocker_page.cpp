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
#include "ui/spam_blocker_page.h"

#include "core/hub.h"
#include "modules/protection/spam_blocker.h"
#include "core/plugin.h"
#include "core/trusted_list.h"
#include "logic/i18n.h"
#include "ui/dialogs.h"
#include "ui/protection_widgets.h"

#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QGuiApplication>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QSpinBox* spin(QWidget* parent, const char* name, int min, int max, const QString& suffix = QString())
{
    auto* s = new QSpinBox(parent);
    s->setObjectName(QLatin1String(name));
    s->setRange(min, max);
    s->setSuffix(suffix);
    return s;
}
QCheckBox* check(QWidget* parent, const char* name, const QString& text)
{
    auto* c = new QCheckBox(text, parent);
    c->setObjectName(QLatin1String(name));
    return c;
}
}  // namespace

// ---------------------------------------------------------------- SpamTypeRulesWidget
SpamTypeRulesWidget::SpamTypeRulesWidget(QWidget* parent) : QWidget(parent)
{
    blockAll_ = check(this, "blockAll", i18n("Block all of these"));
    blockEmpty_ = check(this, "blockEmpty", i18n("Block empty ones"));
    blockLong_ = check(this, "blockLong", i18n("Block longer than"));
    maxLength_ = spin(this, "maxLength", 1, 8192, i18n(" characters"));
    blockDuplicates_ = check(this, "blockDuplicates", i18n("Block the same text again within"));
    duplicateSeconds_ = spin(this, "duplicateSeconds", 1, 3600, i18n(" s"));
    blockFlood_ = check(this, "blockFlood", i18n("Block more than"));
    floodCount_ = spin(this, "floodCount", 1, 100);
    floodSeconds_ = spin(this, "floodSeconds", 1, 3600, i18n(" s"));
    blockedWords_ = new QPlainTextEdit(this);
    blockedWords_->setObjectName(QStringLiteral("blockedWords"));
    blockedWords_->setPlaceholderText(i18n("One word or phrase per line (case-insensitive)"));

    auto* g = new QGridLayout;
    g->addWidget(blockAll_, 0, 0, 1, 4);
    g->addWidget(blockEmpty_, 1, 0, 1, 4);
    g->addWidget(blockLong_, 2, 0);
    g->addWidget(maxLength_, 2, 1);
    g->addWidget(blockDuplicates_, 3, 0);
    g->addWidget(duplicateSeconds_, 3, 1);
    g->addWidget(blockFlood_, 4, 0);
    g->addWidget(floodCount_, 4, 1);
    g->addWidget(new QLabel(i18n("from one sender within"), this), 4, 2);
    g->addWidget(floodSeconds_, 4, 3);
    g->setColumnStretch(4, 1);
    auto* l = new QVBoxLayout(this);
    l->addLayout(g);
    l->addWidget(new QLabel(i18n("Blocked words:"), this));
    l->addWidget(blockedWords_, 1);

    for (QCheckBox* c : {blockAll_, blockLong_, blockDuplicates_, blockFlood_})
        connect(c, &QCheckBox::toggled, this, &SpamTypeRulesWidget::updateEnabled);
}

void SpamTypeRulesWidget::setRules(const SpamTypeRules& r)
{
    blockAll_->setChecked(r.blockAll);
    blockEmpty_->setChecked(r.blockEmpty);
    blockLong_->setChecked(r.blockLong);
    maxLength_->setValue(r.maxLength);
    blockDuplicates_->setChecked(r.blockDuplicates);
    duplicateSeconds_->setValue(r.duplicateSeconds);
    blockFlood_->setChecked(r.blockFlood);
    floodCount_->setValue(r.floodCount);
    floodSeconds_->setValue(r.floodSeconds);
    blockedWords_->setPlainText(r.blockedWords.join(QLatin1Char('\n')));
    updateEnabled();
}

SpamTypeRules SpamTypeRulesWidget::rules() const
{
    SpamTypeRules r;
    r.blockAll = blockAll_->isChecked();
    r.blockEmpty = blockEmpty_->isChecked();
    r.blockLong = blockLong_->isChecked();
    r.maxLength = maxLength_->value();
    r.blockDuplicates = blockDuplicates_->isChecked();
    r.duplicateSeconds = duplicateSeconds_->value();
    r.blockFlood = blockFlood_->isChecked();
    r.floodCount = floodCount_->value();
    r.floodSeconds = floodSeconds_->value();
    for (const QString& w : blockedWords_->toPlainText().split(QLatin1Char('\n')))
        if (!w.trimmed().isEmpty())
            r.blockedWords << w.trimmed();
    return r;
}

void SpamTypeRulesWidget::updateEnabled()
{
    const bool rest = !blockAll_->isChecked();  // "block all" makes the other rules irrelevant
    for (QWidget* w : std::initializer_list<QWidget*>{blockEmpty_, blockLong_, blockDuplicates_, blockFlood_, blockedWords_})
        w->setEnabled(rest);
    maxLength_->setEnabled(rest && blockLong_->isChecked());
    duplicateSeconds_->setEnabled(rest && blockDuplicates_->isChecked());
    floodCount_->setEnabled(rest && blockFlood_->isChecked());
    floodSeconds_->setEnabled(rest && blockFlood_->isChecked());
}

// ---------------------------------------------------------------- SpamBlockerPage
SpamBlockerPage::SpamBlockerPage(QWidget* parent) : SettingsPage(parent)
{
    enabled_ = check(this, "enabled", i18n("Enable Spam Blocker: hide spam pokes and messages"));
    auto* scopeBox = new QGroupBox(i18n("Active on"), this);
    scope_ = new ServerScopeWidget(scopeBox);
    (new QVBoxLayout(scopeBox))->addWidget(scope_);
    exemptTrusted_ = check(this, "exemptTrusted", i18n("Never block clients on the Trusted List"));

    auto* tabs = new QTabWidget(this);
    tabs->setUsesScrollButtons(false);  // the window grows until every tab fits, however long its text is
    tabs->setObjectName(QStringLiteral("types"));
    const auto addTab = [tabs](SpamTypeRulesWidget*& w, const char* name, const QString& title) {
        w = new SpamTypeRulesWidget(tabs);
        w->setObjectName(QLatin1String(name));
        tabs->addTab(w, title);
    };
    addTab(pokes_, "pokes", i18n("Pokes"));
    addTab(privateMsgs_, "privateMsgs", i18n("Private Messages"));
    addTab(channelMsgs_, "channelMsgs", i18n("Channel Messages"));
    addTab(serverMsgs_, "serverMsgs", i18n("Server Messages"));

    noteInChat_ = check(this, "noteInChat", i18n("Write a note in the chat when something is blocked"));
    noteIncludesText_ = check(this, "noteIncludesText", i18n("Show the blocked text in that note"));
    connect(noteInChat_, &QCheckBox::toggled, noteIncludesText_, &QWidget::setEnabled);
    autoReply_ = new NotifyActionWidget(i18n("Reply to the sender (at most once per 30 seconds per sender)"), QStringLiteral("{nickname} {me}"), this);
    autoReply_->setObjectName(QStringLiteral("autoReply"));

    // Recently blocked: own tab so the list gets the full height
    recentTab_ = new QWidget(tabs);
    recentTab_->setObjectName(QStringLiteral("recent"));
    blocked_ = new QTreeWidget(recentTab_);
    blocked_->setObjectName(QStringLiteral("blocked"));
    blocked_->setHeaderLabels({i18n("Time"), i18n("Server"), i18nc("kind of a blocked message", "Type"), i18nc("sender of a message", "From"),
                               i18n("Reason"), i18nc("the text of a message", "Text")});
    blocked_->setRootIsDecorated(false);
    blocked_->setSelectionMode(QAbstractItemView::SingleSelection);
    blocked_->header()->setStretchLastSection(true);
    const auto button = [this](const char* name, const QString& text) {
        auto* b = new QPushButton(text, recentTab_);
        b->setObjectName(QLatin1String(name));
        return b;
    };
    showBtn_ = button("showBlocked", i18n("Show Message…"));
    copyBtn_ = button("copyBlocked", i18n("Copy Text"));
    trustBtn_ = button("trustSender", i18n("Trust Sender"));
    auto* clear = button("clearBlocked", i18n("Clear List"));
    connect(showBtn_, &QPushButton::clicked, this, &SpamBlockerPage::showSelected);
    connect(blocked_, &QTreeWidget::itemActivated, this, &SpamBlockerPage::showSelected);
    connect(copyBtn_, &QPushButton::clicked, this, [this] {
        if (QTreeWidgetItem* it = blocked_->currentItem())
            setClipboardText(it->data(5, Qt::UserRole).toString());
    });
    connect(trustBtn_, &QPushButton::clicked, this, &SpamBlockerPage::trustSelected);
    connect(clear, &QPushButton::clicked, this, [] { SpamBlockerModule::clearRecentlyBlocked(); });
    connect(blocked_, &QTreeWidget::currentItemChanged, this, &SpamBlockerPage::updateButtons);
    auto* rl = new QVBoxLayout(recentTab_);
    rl->addWidget(new QLabel(i18n("The last 50 blocked pokes and messages of this TeamSpeak session. Double-click one to read it."), recentTab_));
    rl->addWidget(blocked_);
    auto* rb = new QHBoxLayout;
    rb->addWidget(showBtn_);
    rb->addWidget(copyBtn_);
    rb->addWidget(trustBtn_);
    rb->addStretch(1);
    rb->addWidget(clear);
    rl->addLayout(rb);
    tabs_ = tabs;

    auto* l = new QVBoxLayout(this);
    l->addWidget(enabled_);
    l->addWidget(scopeBox);
    l->addWidget(exemptTrusted_);
    l->addWidget(tabs, 1);
    l->addWidget(noteInChat_);
    l->addWidget(noteIncludesText_);
    l->addWidget(autoReply_);
    tabs->addTab(recentTab_, i18n("Recently Blocked"));

    instance_ = this;
    // A flood blocks many messages in a row, each inside TeamSpeak's message callback: rebuild the list once per
    // 100 ms at most, after the callback.
    refreshTimer_ = new QTimer(this);
    refreshTimer_->setSingleShot(true);
    refreshTimer_->setInterval(100);
    connect(refreshTimer_, &QTimer::timeout, this, &SpamBlockerPage::refreshBlocked);
    connect(&Hub::instance(), &Hub::spamBlocked, this, [this] {
        if (!refreshTimer_->isActive())
            refreshTimer_->start();
    });
}

SpamBlockerPage::~SpamBlockerPage()
{
    if (instance_ == this)
        instance_ = nullptr;
}

void SpamBlockerPage::showRecentlyBlocked()
{
    SettingsWindow::showPage(QStringLiteral("spamblocker"));
    if (instance_)
        instance_->tabs_->setCurrentWidget(instance_->recentTab_);
}

void SpamBlockerPage::updateButtons()
{
    QTreeWidgetItem* it = blocked_->currentItem();
    showBtn_->setEnabled(it);
    copyBtn_->setEnabled(it);
    trustBtn_->setEnabled(it && !it->data(3, Qt::UserRole).toString().isEmpty());
}

void SpamBlockerPage::showSelected()
{
    QTreeWidgetItem* it = blocked_->currentItem();
    if (!it)
        return;
    // on the heap: plugin shutdown deletes every open DOA window, also this one while it runs
    const QPointer<QDialog> d = new QDialog(this);
    d->setObjectName(QStringLiteral("doa_blocked_message"));
    d->setWindowTitle(i18n("Blocked %1").arg(it->text(2)));
    auto* info = new QLabel(i18n("From: %1 (%2)\nServer: %3\nTime: %4\nReason: %5")
                                .arg(it->text(3), it->data(3, Qt::UserRole).toString(), it->text(1), it->data(0, Qt::UserRole).toString(), it->text(4)),
                            d);
    info->setTextFormat(Qt::PlainText);
    info->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* text = new QPlainTextEdit(it->data(5, Qt::UserRole).toString(), d);
    text->setObjectName(QStringLiteral("text"));
    text->setReadOnly(true);
    if (text->toPlainText().isEmpty())
        text->setPlaceholderText(i18n("(empty)"));
    auto* copy = new QPushButton(i18n("Copy Text"), d);
    copy->setObjectName(QStringLiteral("copy"));
    auto* close = new QPushButton(i18n("Close"), d);
    close->setObjectName(QStringLiteral("close"));
    close->setDefault(true);
    connect(copy, &QPushButton::clicked, d, [text] { setClipboardText(text->toPlainText()); });
    connect(close, &QPushButton::clicked, d, &QDialog::accept);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(copy);
    buttons->addStretch(1);
    buttons->addWidget(close);
    auto* l = new QVBoxLayout(d);
    l->addWidget(info);
    l->addWidget(text, 1);
    l->addLayout(buttons);
    d->resize(520, 320);
    d->exec();
    delete d.data();
}

void SpamBlockerPage::trustSelected()
{
    QTreeWidgetItem* it = blocked_->currentItem();
    const QString uid = it ? it->data(3, Qt::UserRole).toString() : QString();
    if (uid.isEmpty())
        return;
    Plugin::instance().trusted().addClient(uid, it->text(3));
    const QString msg = exemptTrusted_->isChecked()
                            ? i18n("%1 is now on the Trusted List. Spam Blocker will not block them any more.")
                            : i18n("%1 is now on the Trusted List. Turn on \"Never block clients on the Trusted List\" so Spam Blocker lets them through.");
    infoBox(this, msg.arg(it->text(3)));
}

void SpamBlockerPage::load()
{
    const SpamConfig c = SpamBlockerModule::config();
    enabled_->setChecked(c.enabled);
    scope_->setScope(c.scope);
    exemptTrusted_->setChecked(c.exemptTrusted);
    pokes_->setRules(c.pokes);
    privateMsgs_->setRules(c.privateMsgs);
    channelMsgs_->setRules(c.channelMsgs);
    serverMsgs_->setRules(c.serverMsgs);
    noteInChat_->setChecked(c.noteInChat);
    noteIncludesText_->setChecked(c.noteIncludesText);
    noteIncludesText_->setEnabled(c.noteInChat);
    autoReply_->setAction(c.autoReply);
    refreshBlocked();
}

void SpamBlockerPage::apply()
{
    SpamConfig c = SpamBlockerModule::config();
    c.enabled = enabled_->isChecked();
    c.scope = scope_->scope();
    c.exemptTrusted = exemptTrusted_->isChecked();
    c.pokes = pokes_->rules();
    c.privateMsgs = privateMsgs_->rules();
    c.channelMsgs = channelMsgs_->rules();
    c.serverMsgs = serverMsgs_->rules();
    c.noteInChat = noteInChat_->isChecked();
    c.noteIncludesText = noteIncludesText_->isChecked();
    c.autoReply = autoReply_->action();
    SpamBlockerModule::saveConfig(c);
}

void SpamBlockerPage::refreshBlocked()
{
    // Keep the entry the user selected: during a flood new entries arrive while they read or click "Trust Sender".
    const QVariant selected = blocked_->currentItem() ? blocked_->currentItem()->data(1, Qt::UserRole) : QVariant();
    QTreeWidgetItem* reselect = nullptr;
    blocked_->clear();
    for (const auto& b : SpamBlockerModule::recentlyBlocked()) {
        auto* it = new QTreeWidgetItem(blocked_, {b.time.toString(QStringLiteral("HH:mm:ss")), b.server, i18n(b.type), b.nick, i18n(b.reason),
                                                  QString(b.text).replace(QLatin1Char('\n'), QLatin1Char(' '))});
        it->setData(0, Qt::UserRole, b.time.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        it->setData(1, Qt::UserRole, b.id);
        it->setData(3, Qt::UserRole, b.uid);
        it->setData(5, Qt::UserRole, b.text);
        it->setToolTip(3, plainToolTip(b.uid));
        it->setToolTip(5, plainToolTip(b.text));
        if (selected.isValid() && selected.toULongLong() == b.id)
            reselect = it;
    }
    for (int i = 0; i < blocked_->columnCount() - 1; ++i)
        blocked_->resizeColumnToContents(i);
    if (reselect)
        blocked_->setCurrentItem(reselect);
    else if (!selected.isValid() && blocked_->topLevelItemCount() > 0)
        blocked_->setCurrentItem(blocked_->topLevelItem(0));  // nothing was selected yet: the newest
    updateButtons();
}

}  // namespace doa
