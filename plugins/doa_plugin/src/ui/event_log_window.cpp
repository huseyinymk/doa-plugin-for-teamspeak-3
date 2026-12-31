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
#include "ui/event_log_window.h"

#include "core/event_log.h"
#include "core/hub.h"
#include "core/plugin.h"
#include "logic/i18n.h"
#include "logic/text_cut.h"
#include "logic/text_fold.h"
#include "core/server_state.h"
#include "ui/dialogs.h"
#include "ui/protection_widgets.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<EventLogWindow> g_window;
// (English: the key of a row's type, shown through i18n())
const QString kTypes[] = {I18N_NOOP("Connection"), I18N_NOOP("Move"),    I18N_NOOP("Kick/Ban"), I18N_NOOP("Message"), I18N_NOOP("Poke"),
                          I18N_NOOP("Channel"),    I18N_NOOP("Client"),  I18N_NOOP("Server"),   I18N_NOOP("Error"),   I18N_NOOP("Talk")};
}  // namespace

void EventLogWindow::open()
{
    if (!g_window)
        g_window = new EventLogWindow(mainWindowWidget());
    showInFront(g_window);
}

EventLogWindow::EventLogWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_event_log"));
    setWindowTitle(i18n("DOA Plugin: Event Log"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* typesRow = new QHBoxLayout;
    for (const QString& t : kTypes) {
        auto* c = new QCheckBox(i18n(t), this);
        c->setObjectName(QStringLiteral("type_") + QString(t).remove(QLatin1Char('/')));
        c->setChecked(t != QLatin1String("Talk"));  // talking is very chatty: off by default
        connect(c, &QCheckBox::toggled, this, &EventLogWindow::rebuild);
        if (t == QLatin1String("Talk"))  // switched off: not even made (it would push the other rows out)
            connect(c, &QCheckBox::toggled, this, [](bool on) { evlog::setTalkWanted(on); });
        types_.insert(t, c);
        typesRow->addWidget(c);
    }
    typesRow->addStretch(1);

    filter_ = new QLineEdit(this);
    filter_->setObjectName(QStringLiteral("filter"));
    filter_->setPlaceholderText(i18n("Filter text"));
    filter_->setClearButtonEnabled(true);
    pause_ = new QCheckBox(i18n("Pause"), this);
    pause_->setObjectName(QStringLiteral("pause"));
    auto* clear = new QPushButton(i18n("Clear"), this);
    clear->setObjectName(QStringLiteral("clear"));
    limit_ = new QSpinBox(this);
    limit_->setObjectName(QStringLiteral("limit"));
    limit_->setRange(100, 100000);
    limit_->setKeyboardTracking(false);  // applied when typing is done, not at every digit
    limit_->setSingleStep(500);
    limit_->setValue(2000);
    limit_->setSuffix(i18n(" lines"));
    auto* tools = new QHBoxLayout;
    tools->addWidget(filter_, 1);
    tools->addWidget(new QLabel(i18n("Keep:"), this));
    tools->addWidget(limit_);
    tools->addWidget(pause_);
    tools->addWidget(clear);

    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("events"));
    tree_->setHeaderLabels({i18n("Time"), i18n("Server"), i18n("Type"), i18n("Event")});
    tree_->setRootIsDecorated(false);
    tree_->setUniformRowHeights(true);
    tree_->header()->setStretchLastSection(true);

    auto* note = new QLabel(i18n("Events are recorded only while this window is open."), this);
    auto* l = new QVBoxLayout(this);
    l->addLayout(typesRow);
    l->addLayout(tools);
    l->addWidget(tree_, 1);
    l->addWidget(note);

    filterDelay_ = new QTimer(this);  // the list is filtered when typing pauses, not at every key
    filterDelay_->setSingleShot(true);
    filterDelay_->setInterval(150);
    connect(filter_, &QLineEdit::textChanged, filterDelay_, qOverload<>(&QTimer::start));
    connect(filterDelay_, &QTimer::timeout, this, &EventLogWindow::rebuild);
    connect(clear, &QPushButton::clicked, this, [this] {
        ring_.clear();
        held_.clear();
        updatePauseText();
        rebuild();
    });
    connect(limit_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int v) {
        ring_.setLimit(v);
        rebuild();
    });
    // paused: the list stands still, new events wait (up to the line limit) and are added when it goes on
    connect(pause_, &QCheckBox::toggled, this, [this](bool paused) {
        if (paused)
            return;
        // talking recorded before Talk was switched off would only push the other rows out
        const bool talk = types_.value(QStringLiteral("Talk"))->isChecked();
        for (const EventRow& row : std::as_const(held_))
            if (talk || row.type != QLatin1String("Talk"))
                ring_.add(row);
        held_.clear();
        updatePauseText();
        rebuild();
    });
    connect(&Hub::instance(), &Hub::eventLogged, this, &EventLogWindow::onEvent);
    evlog::addListener();
    evlog::setTalkWanted(types_.value(QStringLiteral("Talk"))->isChecked());
    sizeToScreen(this, 0.6, 0.5);
}

EventLogWindow::~EventLogWindow()
{
    evlog::removeListener();
    evlog::setTalkWanted(false);
}

void EventLogWindow::updatePauseText()
{
    pause_->setText(held_.isEmpty() ? i18n("Pause") : i18n("Pause (%1 waiting)").arg(held_.size()));
}

bool EventLogWindow::passes(const EventRow& row) const
{
    const QCheckBox* box = types_.value(row.type);
    if (box && !box->isChecked())
        return false;
    return filterFold_.isEmpty() || row.search.contains(filterFold_);
}

QTreeWidgetItem* EventLogWindow::makeItem(const EventRow& row)
{
    auto* it = new QTreeWidgetItem({row.time.toString(QStringLiteral("HH:mm:ss")), row.server, i18n(row.type), oneLine(row.text)});
    it->setToolTip(3, plainToolTip(row.text));  // a message like "<img …>" is no markup
    items_.insert(row.serial, it);
    return it;
}

void EventLogWindow::onEvent(uint64 sch, const QString& type, const QString& text)
{
    EventRow row;
    row.time = QDateTime::currentDateTime();
    row.server = Plugin::instance().state().serverName(sch);
    row.type = type;
    row.text = text;
    row.search = searchFold(row.server + QChar(0x1F) + text);  // case, Turkish İ/ı, NFC
    if (pause_->isChecked()) {
        held_.append(row);
        while (held_.size() > ring_.limit())
            held_.removeFirst();
        updatePauseText();
        return;
    }
    if (const auto dropped = ring_.add(row))
        delete items_.take(*dropped);
    const EventRow& added = ring_.rows().last();
    if (!passes(added))
        return;
    QScrollBar* bar = tree_->verticalScrollBar();
    const bool atBottom = bar->value() >= bar->maximum() - 2;
    tree_->addTopLevelItem(makeItem(added));
    if (atBottom)
        tree_->scrollToBottom();  // follow new events unless the user scrolled up to read
}

void EventLogWindow::rebuild()
{
    filterDelay_->stop();
    filterFold_ = searchFold(filter_->text().trimmed());
    tree_->clear();
    items_.clear();
    QList<QTreeWidgetItem*> shown;
    for (const EventRow& row : ring_.rows())
        if (passes(row))
            shown << makeItem(row);
    tree_->addTopLevelItems(shown);  // in one go (up to 100 000 rows)
    for (int c = 0; c < 3; ++c)
        tree_->resizeColumnToContents(c);
    tree_->scrollToBottom();
}

}  // namespace doa
