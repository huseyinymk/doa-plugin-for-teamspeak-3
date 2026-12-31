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
#include "ui/target_picker.h"

#include "modules/mass_actions/common.h"
#include "modules/protection/context.h"

#include "core/hub.h"
#include "core/plugin.h"
#include "core/server_state.h"
#include "core/trusted_list.h"
#include "logic/ban_duration.h"
#include "logic/i18n.h"
#include "logic/punish_logic.h"
#include "logic/text_fold.h"
#include "ui/dialogs.h"
#include "ui/settings_window.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QScrollBar>
#include <QSpinBox>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {
namespace {

class PluginSource : public IPickerSource {
  public:
    bool connected(uint64 sch) override { return Plugin::instance().state().connected(sch); }
    anyID me(uint64 sch) override { return Plugin::instance().state().me(sch); }
    QList<ChannelInfo> channels(uint64 sch) override { return Plugin::instance().state().channels(sch); }
    QList<ClientInfo> clients(uint64 sch) override { return Plugin::instance().state().clients(sch); }
    bool isTrusted(uint64 sch, const ClientInfo& c) override
    {
        return Plugin::instance().trusted().isTrusted(Plugin::instance().state().serverUid(sch), {c.uid, c.serverGroups, c.channelGroup});
    }
    std::function<bool(const ClientInfo&)> myClients(uint64 sch) override
    {
        return [sch, mine = prot::myConnections()](const ClientInfo& c) { return mine.isMyClient(sch, c.id) || mine.isMyIdentity(sch, c.uid); };
    }
    void subscribeAll(uint64 sch, std::function<void()> done) override { Plugin::instance().state().subscribeAll(sch, std::move(done)); }
    bool busy(uint64) override { return mass::massActionBusy(); }
    void notify(uint64 sch, const QString& msg) override { sch ? printToTab(sch, msg) : printToTab(msg); }
};

QPointer<TargetPicker> g_open;
constexpr int kIdRole = Qt::UserRole + 1;

}  // namespace

IPickerSource& pluginPickerSource()
{
    static PluginSource s;
    return s;
}

TargetPicker* TargetPicker::open(IPickerSource* source, uint64 sch, PickerOptions options, std::function<void(const PickerResult&)> onAccept)
{
    if (!source->connected(sch)) {
        source->notify(sch, i18n("Not connected to a server."));
        return nullptr;
    }
    if (g_open)
        g_open->requestClose();
    auto* p = new TargetPicker(source, sch, std::move(options), std::move(onAccept));
    g_open = p;
    showInFront(p);
    return p;
}

TargetPicker::TargetPicker(IPickerSource* source, uint64 sch, PickerOptions options, std::function<void(const PickerResult&)> onAccept)
    : QWidget(mainWindowWidget(), Qt::Window), source_(source), sch_(sch), options_(std::move(options)), onAccept_(std::move(onAccept))
{
    setObjectName(QStringLiteral("doa_picker"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(QStringLiteral("DOA Plugin - %1").arg(options_.title));
    resize(560, 640);
    buildUi();

    // Live updates are throttled: at most one refresh per 200 ms while moves keep coming (restarting the timer on
    // every move would never refresh on a busy server).
    refreshTimer_ = new QTimer(this);
    refreshTimer_->setSingleShot(true);
    refreshTimer_->setInterval(200);
    connect(refreshTimer_, &QTimer::timeout, this, &TargetPicker::refresh);
    const auto refreshSoon = [this](uint64 sch) {
        if (sch == sch_ && !refreshTimer_->isActive())
            refreshTimer_->start();
    };
    connect(&Hub::instance(), &Hub::clientMoved, this, [refreshSoon](const ClientMoveEvent& ev) { refreshSoon(ev.sch); });
    connect(&Hub::instance(), &Hub::clientUpdated, this, refreshSoon);  // renamed
    connect(&Hub::instance(), &Hub::connectStatusChanged, this, [this](uint64 sch, int status) {
        if (sch == sch_ && status == STATUS_DISCONNECTED) {
            source_->notify(sch_, i18n("Disconnected; %1 was cancelled.").arg(options_.title));
            requestClose();
        }
    });

    if (options_.everyone) {
        loading_ = true;
        updateState();
        QPointer<TargetPicker> self = this;
        source_->subscribeAll(sch_, [self] {
            if (!self)
                return;
            self->loading_ = false;
            self->populate();
        });
    } else {
        populate();
    }
}

void TargetPicker::buildUi()
{
    auto* root = new QVBoxLayout(this);
    if (!options_.description.isEmpty()) {
        auto* d = new QLabel(options_.description, this);
        d->setTextFormat(Qt::PlainText);  // a channel name like "<b>x" is no markup
        d->setWordWrap(true);
        root->addWidget(d);
    }
    auto* form = new QFormLayout;
    if (options_.subjectMax > 0) {
        subject_ = new QLineEdit(this);
        subject_->setMaxLength(options_.subjectMax);
        subject_->setObjectName(QStringLiteral("subject"));
        form->addRow(i18n("Subject:"), subject_);
    }
    if (options_.messageField) {
        messageCounter_ = new QLabel(this);
        messageCounter_->setObjectName(QStringLiteral("messageCounter"));
        QWidget* field = nullptr;
        if (options_.multiline) {
            messageMulti_ = new QPlainTextEdit(this);
            messageMulti_->setObjectName(QStringLiteral("message"));
            messageMulti_->setMaximumHeight(110);
            connect(messageMulti_, &QPlainTextEdit::textChanged, this, &TargetPicker::updateState);
            field = messageMulti_;
        } else {
            message_ = new QLineEdit(this);
            message_->setObjectName(QStringLiteral("message"));
            if (options_.messageMax > 0)
                message_->setMaxLength(options_.messageMax);
            connect(message_, &QLineEdit::textChanged, this, &TargetPicker::updateState);
            field = message_;
        }
        auto* row = new QHBoxLayout;
        row->addWidget(field, 1);
        row->addWidget(messageCounter_);
        form->addRow(i18n("Message:"), row);
    }
    if (options_.reasonField) {
        reason_ = new QLineEdit(this);
        reason_->setObjectName(QStringLiteral("reason"));
        reason_->setMaxLength(TS3_MAX_SIZE_REASON_MESSAGE);
        reasonCounter_ = new QLabel(this);
        connect(reason_, &QLineEdit::textChanged, this, &TargetPicker::updateState);
        auto* row = new QHBoxLayout;
        row->addWidget(reason_, 1);
        row->addWidget(reasonCounter_);
        form->addRow(i18n("Reason:"), row);
    }
    if (options_.banFields) {
        banAmount_ = new QSpinBox(this);
        banAmount_->setObjectName(QStringLiteral("banAmount"));
        banAmount_->setRange(1, 999999);
        banAmount_->setValue(1);
        banUnit_ = new QComboBox(this);
        banUnit_->setObjectName(QStringLiteral("banUnit"));
        banUnit_->addItems({i18n("Seconds"), i18n("Minutes"), i18n("Hours"), i18n("Days")});
        banUnit_->setCurrentIndex(3);
        banPermanent_ = new QCheckBox(i18n("Permanent"), this);
        banPermanent_->setObjectName(QStringLiteral("banPermanent"));
        connect(banPermanent_, &QCheckBox::toggled, this, [this](bool on) {
            banAmount_->setEnabled(!on);
            banUnit_->setEnabled(!on);
        });
        auto* row = new QHBoxLayout;
        row->addWidget(banAmount_);
        row->addWidget(banUnit_);
        row->addWidget(banPermanent_);
        row->addStretch();
        form->addRow(i18n("Duration:"), row);
    }
    if (options_.closeChatTabsOption) {
        closeTabs_ = new QCheckBox(i18n("Close chat tabs after sending"), this);
        closeTabs_->setObjectName(QStringLiteral("closeChatTabs"));
        form->addRow(QString(), closeTabs_);
    }
    root->addLayout(form);

    auto* tools = new QHBoxLayout;
    search_ = new QLineEdit(this);
    search_->setObjectName(QStringLiteral("search"));
    search_->setPlaceholderText(i18n("Search clients…"));
    connect(search_, &QLineEdit::textChanged, this, &TargetPicker::rebuildTree);
    auto* all = new QPushButton(i18n("Select All"), this);
    all->setObjectName(QStringLiteral("selectAll"));
    all->setToolTip(i18n("Ticks every client shown (only search matches while searching), except clients on the "
                                   "Trusted List (tick those by hand)."));
    auto* none = new QPushButton(i18n("Select None"), this);
    none->setObjectName(QStringLiteral("selectNone"));
    none->setToolTip(i18n("Unticks every client shown (only search matches while searching)."));
    // While searching, only the rows shown change: hidden clients keep their tick.
    const auto tickShown = [this](bool on) {
        const QString needle = searchNeedle();
        if (needle.isEmpty()) {
            selection_.setAll(on);
        } else {
            for (const TargetClient& c : selection_.clients())
                if (matches(c, needle))
                    selection_.setChecked(c.id, on && !c.trusted);  // like setAll: trusted ones only by hand
        }
        rebuildTree();
    };
    connect(all, &QPushButton::clicked, this, [tickShown] { tickShown(true); });
    connect(none, &QPushButton::clicked, this, [tickShown] { tickShown(false); });
    tools->addWidget(search_, 1);
    tools->addWidget(all);
    tools->addWidget(none);
    root->addLayout(tools);

    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("targets"));
    tree_->setHeaderHidden(true);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tree_, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* it, int) {
        if (rebuilding_ || !it->data(0, kIdRole).isValid())
            return;
        selection_.setChecked(static_cast<anyID>(it->data(0, kIdRole).toUInt()), it->checkState(0) == Qt::Checked);
        lastSignature_.clear();  // it described the row before this tick
        updateState();
    });
    connect(tree_, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        QTreeWidgetItem* it = tree_->itemAt(pos);
        if (!it || !it->data(0, kIdRole).isValid())
            return;
        const anyID id = static_cast<anyID>(it->data(0, kIdRole).toUInt());
        const TargetClient c = selection_.client(id);
        if (c.trusted)
            return;
        QPointer<TargetPicker> self = this;
        ++modalDepth_;
        const bool yes = askYesNo(this, i18n("Add %1 to the Trusted List?").arg(c.nickname), true);
        if (!self)
            return;
        --modalDepth_;
        if (closePending_) {
            close();
            return;
        }
        if (yes) {
            Plugin::instance().trusted().addClient(c.uid, c.nickname);
            refresh();  // becomes "(Trusted)" and unticked
        }
    });
    root->addWidget(tree_, 1);

    auto* bottom = new QHBoxLayout;
    counter_ = new QLabel(this);
    counter_->setObjectName(QStringLiteral("counter"));
    run_ = new QPushButton(this);
    run_->setObjectName(QStringLiteral("run"));
    run_->setDefault(true);
    auto* cancel = new QPushButton(i18n("Cancel"), this);
    cancel->setObjectName(QStringLiteral("cancel"));
    connect(run_, &QPushButton::clicked, this, &TargetPicker::run);
    connect(cancel, &QPushButton::clicked, this, &QWidget::close);
    bottom->addWidget(counter_, 1);
    bottom->addWidget(run_);
    bottom->addWidget(cancel);
    root->addLayout(bottom);
    if (options_.enterRuns)
        tree_->setFocus();  // not the search field (the first one): Enter right after opening runs the action
}

void TargetPicker::requestClose()
{
    // Closing while one of our modal dialogs runs would delete this window (and the stack dialog parented
    // to it) from inside the dialog's event loop. Defer: close the modal, finish once it has returned.
    if (modalDepth_ > 0) {
        closePending_ = true;
        if (QWidget* modal = QApplication::activeModalWidget(); modal && modal->objectName().startsWith(QLatin1String("doa_")))
            modal->close();
        return;
    }
    close();
}

void TargetPicker::closeEvent(QCloseEvent* ev)
{
    if (modalDepth_ > 0) {
        ev->ignore();
        requestClose();
        return;
    }
    QWidget::closeEvent(ev);
}

void TargetPicker::keyPressEvent(QKeyEvent* ev)
{
    const bool enter = ev->key() == Qt::Key_Return || ev->key() == Qt::Key_Enter;
    if (auto* button = qobject_cast<QPushButton*>(focusWidget()); enter && button) {
        button->click();  // (outside a QDialog a button passes Enter on)
        return;
    }
    if (options_.enterRuns && enter) {
        // not from the search field (it passes Enter on): the action would also take the ticked clients the search hides
        if (focusWidget() != search_ && run_->isEnabled())
            run();
        return;
    }
    QWidget::keyPressEvent(ev);
}

QList<TargetClient> TargetPicker::visibleClients()
{
    const anyID me = source_->me(sch_);
    const auto mine = source_->myClients(sch_);  // once, not for every client
    QList<TargetClient> list;
    for (const ClientInfo& c : source_->clients(sch_))
        if (!c.isQuery && c.id != me && !mine(c) && (!options_.filter || options_.filter(c)))
            list.append({c.id, c.uid, c.nickname, c.channel, source_->isTrusted(sch_, c)});
    return list;
}

QString TargetPicker::searchNeedle() const { return searchFold(search_->text().trimmed()); }  // case, Turkish İ/ı, NFC

bool TargetPicker::matches(const TargetClient& c, const QString& needle) { return needle.isEmpty() || searchFold(c.nickname).contains(needle); }

void TargetPicker::populate()
{
    selection_.reset(visibleClients());
    rebuildTree();
}

void TargetPicker::refresh()
{
    if (loading_)
        return;
    QSet<anyID> present;
    for (const TargetClient& c : visibleClients()) {
        present.insert(c.id);
        selection_.upsert(c);
    }
    for (const TargetClient& c : selection_.clients())
        if (!present.contains(c.id))
            selection_.remove(c.id);
    rebuildTree();
}

void TargetPicker::rebuildTree()
{
    const QString needle = searchNeedle();
    QHash<uint64, QList<TargetClient>> byChannel;
    for (const TargetClient& c : selection_.clients())
        if (matches(c, needle))
            byChannel[c.channelId].append(c);
    const QList<ChannelInfo> channels = source_->channels(sch_);

    // Skip when nothing visible changed, so rows do not jump under the mouse.
    QString signature = needle;
    for (const ChannelInfo& ch : channels)
        for (const TargetClient& c : byChannel.value(ch.id))
            signature += QStringLiteral("|%1/%2/%3/%4/%5").arg(QString::number(ch.id), QString::number(c.id), c.nickname, QString::number(c.trusted), QString::number(selection_.isChecked(c.id)));
    if (signature == lastSignature_ && tree_->topLevelItemCount() > 0) {
        updateState();
        return;
    }
    lastSignature_ = signature;

    const int scroll = tree_->verticalScrollBar()->value();
    const QVariant currentId = tree_->currentItem() ? tree_->currentItem()->data(0, kIdRole) : QVariant();
    rebuilding_ = true;
    tree_->clear();
    QFont bold = tree_->font();
    bold.setBold(true);
    for (const ChannelInfo& ch : channels) {
        const auto clients = byChannel.value(ch.id);
        if (clients.isEmpty())
            continue;
        auto* chItem = new QTreeWidgetItem(tree_, {QString(ch.depth * 2, QLatin1Char(' ')) + ch.name});
        chItem->setFont(0, bold);
        chItem->setFlags(Qt::ItemIsEnabled);
        for (const TargetClient& c : clients) {
            auto* it = new QTreeWidgetItem(chItem, {c.trusted ? i18n("%1 (Trusted)").arg(c.nickname) : c.nickname});
            it->setData(0, kIdRole, c.id);
            it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
            it->setCheckState(0, selection_.isChecked(c.id) ? Qt::Checked : Qt::Unchecked);
            if (currentId.isValid() && currentId.toUInt() == c.id)
                tree_->setCurrentItem(it);
        }
    }
    tree_->expandAll();
    tree_->verticalScrollBar()->setValue(scroll);
    rebuilding_ = false;
    updateState();
}

void TargetPicker::updateState()
{
    const int n = selection_.checkedCount();
    counter_->setText(loading_ ? i18n("Loading clients…") : i18n("%1 selected · %2 excluded").arg(n).arg(selection_.excludedCount()));
    run_->setText(withCount(options_.actionButtonText, n));
    bool ok = !loading_ && n > 0;
    QString text;
    if (message_)
        text = message_->text();
    else if (messageMulti_)
        text = messageMulti_->toPlainText();
    if (options_.messageRequired && text.trimmed().isEmpty())
        ok = false;
    if (options_.messageMax > 0 && text.size() > options_.messageMax)
        ok = false;  // (the multi-line field has no limit of its own)
    if (messageCounter_)
        messageCounter_->setText(options_.messageMax > 0 ? QStringLiteral("%1/%2").arg(text.size()).arg(options_.messageMax) : QStringLiteral("%1").arg(text.size()));
    if (reasonCounter_)
        reasonCounter_->setText(QStringLiteral("%1/%2").arg(reason_->text().size()).arg(TS3_MAX_SIZE_REASON_MESSAGE));
    run_->setEnabled(ok);
}

void TargetPicker::run()
{
    if (source_->busy(sch_)) {
        // the window stays open with everything typed; Run works again once the other action has finished
        source_->notify(sch_, i18n("Another action is still running. Use Mass Actions > Cancel Running Action first."));
        return;
    }
    refresh();  // drop clients that left meanwhile
    PickerResult r;
    r.targets = selection_.checkedIds();
    r.excluded = selection_.excludedCount();
    if (r.targets.isEmpty())
        return;
    for (anyID id : r.targets) {
        r.uids.insert(id, selection_.client(id).uid);
        r.names.insert(id, selection_.client(id).nickname);
    }
    if (message_)
        r.message = message_->text();
    if (messageMulti_)
        r.message = messageMulti_->toPlainText();
    if (subject_)
        r.subject = subject_->text();
    if (reason_)
        r.reason = reason_->text();
    if (banAmount_)
        r.banSeconds = banSeconds(banAmount_->value(), static_cast<DurationUnit>(banUnit_->currentIndex()), banPermanent_->isChecked());
    if (closeTabs_)
        r.closeChatTabs = closeTabs_->isChecked();
    if (!options_.confirmText.isEmpty()) {
        QPointer<TargetPicker> self = this;
        ++modalDepth_;
        const bool yes = confirmDangerous(this, withCount(options_.confirmText, r.targets.size()).arg(r.excluded));
        if (!self)
            return;
        --modalDepth_;
        if (closePending_) {  // disconnected / replaced while the confirmation was open: do nothing
            close();
            return;
        }
        if (!yes)
            return;
        if (source_->busy(sch_)) {  // something started while the confirmation was open
            source_->notify(sch_, i18n("Another action is still running. Use Mass Actions > Cancel Running Action first."));
            return;
        }
    }
    if (onAccept_)
        onAccept_(r);
    close();
}

}  // namespace doa
