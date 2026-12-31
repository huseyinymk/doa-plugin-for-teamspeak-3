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
#include "ui/chat_log_window.h"

#include "logic/chatlog/chat_export.h"
#include "logic/i18n.h"
#include "modules/tools/chat_logger.h"
#include "ui/dialogs.h"
#include "ui/protection_widgets.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace doa {

namespace {
QPointer<ChatLogWindow> g_window;
constexpr int kPage = 500;
const QDate kAnyDate(2000, 1, 1);
// Month and day names of the chosen language, but always with the digits 0-9 (the field is typed into).
QLocale dateLocale()
{
    const QLocale chosen(currentLanguage());
    return chosen.zeroDigit() == QLatin1Char('0') ? chosen : QLocale(QLocale::English);
}

enum Col { ColTime, ColServer, ColKind, ColChannel, ColFrom, ColTo, ColText };

}  // namespace

void ChatLogWindow::open()
{
    if (!ChatLoggerModule::db()) {
        warningBox(mainWindowWidget(), i18n("The chat log could not be opened (see the DOA Plugin log)."));
        return;
    }
    if (!g_window)
        g_window = new ChatLogWindow(mainWindowWidget());
    g_window->reload();
    showInFront(g_window);
}

ChatLogWindow::ChatLogWindow(QWidget* parent) : QWidget(parent, Qt::Window)
{
    setObjectName(QStringLiteral("doa_chat_log"));
    setWindowTitle(i18n("DOA Plugin: Chat Log"));
    setAttribute(Qt::WA_DeleteOnClose);

    const auto edit = [this](const char* name, const QString& placeholder) {
        auto* e = new QLineEdit(this);
        e->setObjectName(QLatin1String(name));
        e->setPlaceholderText(placeholder);
        e->setClearButtonEnabled(true);
        return e;
    };
    const auto date = [this](const char* name) {
        auto* d = new QDateEdit(this);
        d->setObjectName(QLatin1String(name));
        d->setCalendarPopup(true);
        d->setLocale(dateLocale());
        d->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        d->setMinimumDate(kAnyDate);
        d->setSpecialValueText(i18nc("date filter: no limit", "Any"));
        d->setDate(kAnyDate);
        return d;
    };
    server_ = new QComboBox(this);
    server_->setObjectName(QStringLiteral("server"));
    server_->addItem(i18n("All servers"), QString());
    if (ChatLogDb* db = ChatLoggerModule::db())
        for (const auto& s : db->servers())
            server_->addItem(s.second.isEmpty() ? s.first : s.second, s.first);
    kind_ = new QComboBox(this);
    kind_->setObjectName(QStringLiteral("kind"));
    kind_->addItem(i18n("All kinds"), QString());
    kind_->addItem(i18nc("kind of a chat message", "Private"), QStringLiteral("private"));
    kind_->addItem(i18n("Channel"), QStringLiteral("channel"));
    kind_->addItem(i18n("Server"), QStringLiteral("server"));
    kind_->addItem(i18nc("kind of a chat message", "Poke"), QStringLiteral("poke"));
    channel_ = edit("channel", i18n("Channel"));
    person_ = edit("person", i18n("Nickname or unique ID"));
    from_ = date("from");
    to_ = date("to");
    search_ = edit("search", i18n("Search the text"));
    conversation_ = new QCheckBox(i18n("Conversation (private messages with this person, oldest first)"), this);
    conversation_->setObjectName(QStringLiteral("conversation"));

    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("entries"));
    tree_->setHeaderLabels({i18n("Time"), i18n("Server"), i18nc("kind of a chat message", "Kind"), i18n("Channel"), i18nc("sender of a message", "From"),
                            i18nc("recipient of a message", "To"), i18nc("the text of a message", "Text")});
    tree_->setRootIsDecorated(false);
    tree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree_->setWordWrap(true);
    tree_->header()->setStretchLastSection(true);
    more_ = new QPushButton(i18n("Load More"), this);
    more_->setObjectName(QStringLiteral("loadMore"));
    auto* clear = new QPushButton(i18n("Clear Filters"), this);
    clear->setObjectName(QStringLiteral("clearFilters"));
    exportPath_ = new QLineEdit(this);
    exportPath_->setObjectName(QStringLiteral("exportPath"));
    exportPath_->setText(QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(QStringLiteral("chat-log")));
    auto* browse = new QPushButton(i18n("Browse…"), this);
    browse->setObjectName(QStringLiteral("browse"));
    exportTxt_ = new QPushButton(i18n("Export Text"), this);
    exportTxt_->setObjectName(QStringLiteral("exportTxt"));
    exportHtml_ = new QPushButton(i18n("Export HTML"), this);
    exportHtml_->setObjectName(QStringLiteral("exportHtml"));
    cancelExport_ = new QPushButton(i18n("Cancel Export"), this);
    cancelExport_->setObjectName(QStringLiteral("cancelExport"));
    cancelExport_->hide();
    exportTimer_ = new QTimer(this);
    exportTimer_->setInterval(5);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("status"));
    status_->setWordWrap(true);
    debounce_ = new QTimer(this);
    debounce_->setSingleShot(true);
    debounce_->setInterval(300);

    connect(debounce_, &QTimer::timeout, this, &ChatLogWindow::reload);
    for (QLineEdit* e : {channel_, person_, search_})
        connect(e, &QLineEdit::textChanged, debounce_, qOverload<>(&QTimer::start));
    for (QComboBox* c : {server_, kind_})
        connect(c, qOverload<int>(&QComboBox::currentIndexChanged), debounce_, qOverload<>(&QTimer::start));
    for (QDateEdit* d : {from_, to_})
        connect(d, &QDateEdit::dateChanged, debounce_, qOverload<>(&QTimer::start));
    connect(conversation_, &QCheckBox::toggled, debounce_, qOverload<>(&QTimer::start));
    connect(more_, &QPushButton::clicked, this, &ChatLogWindow::loadMore);
    connect(clear, &QPushButton::clicked, this, [this] {
        for (QLineEdit* e : {channel_, person_, search_})
            e->clear();
        server_->setCurrentIndex(0);
        kind_->setCurrentIndex(0);
        from_->setDate(kAnyDate);
        to_->setDate(kAnyDate);
        conversation_->setChecked(false);
    });
    connect(browse, &QPushButton::clicked, this, [this] {
        // whether an existing file may be replaced is asked when the export starts (the button adds .txt or .html)
        const QString p = askSaveFile(this, i18n("Export Chat Log"), exportPath_->text(), QString(), false);
        if (!p.isEmpty())
            exportPath_->setText(p);
    });
    connect(exportTxt_, &QPushButton::clicked, this, [this] { exportTo(false); });
    connect(exportHtml_, &QPushButton::clicked, this, [this] { exportTo(true); });
    connect(cancelExport_, &QPushButton::clicked, this, [this] { endExport(i18n("Export cancelled; no file was written.")); });
    connect(exportTimer_, &QTimer::timeout, this, &ChatLogWindow::exportPart);

    auto* filters = new QGridLayout;
    filters->addWidget(server_, 0, 0);
    filters->addWidget(kind_, 0, 1);
    filters->addWidget(channel_, 0, 2);
    filters->addWidget(person_, 0, 3);
    filters->addWidget(new QLabel(i18nc("first date of a date range", "From:"), this), 1, 0, Qt::AlignRight);
    filters->addWidget(from_, 1, 1);
    filters->addWidget(new QLabel(i18nc("last date of a date range", "To:"), this), 1, 2, Qt::AlignRight);
    filters->addWidget(to_, 1, 3);
    filters->addWidget(search_, 2, 0, 1, 3);
    filters->addWidget(clear, 2, 3);
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(more_);
    bottom->addStretch(1);
    bottom->addWidget(exportPath_, 2);
    bottom->addWidget(browse);
    bottom->addWidget(exportTxt_);
    bottom->addWidget(exportHtml_);
    bottom->addWidget(cancelExport_);
    auto* l = new QVBoxLayout(this);
    l->addLayout(filters);
    l->addWidget(conversation_);
    l->addWidget(tree_, 1);
    l->addWidget(status_);
    l->addLayout(bottom);
    sizeToScreen(this, 0.65, 0.6);
}

ChatQuery ChatLogWindow::query() const
{
    ChatQuery q;
    q.serverUid = server_->currentData().toString();
    q.kind = kind_->currentData().toString();
    q.channel = channel_->text();
    q.person = person_->text();
    q.text = search_->text();
    if (from_->date() > kAnyDate)
        q.from = from_->date();
    if (to_->date() > kAnyDate)
        q.to = to_->date();
    if (conversation_->isChecked()) {
        q.kind = QStringLiteral("private");
        q.oldestFirst = true;
    }
    return q;
}

void ChatLogWindow::reload()
{
    tree_->clear();
    shown_.clear();
    loadMore();
}

void ChatLogWindow::loadMore()
{
    ChatLogDb* db = ChatLoggerModule::db();
    if (!db) {
        status_->setText(i18n("The chat log is closed."));
        return;
    }
    // after the last row shown (not OFFSET n: that walks through every earlier row of a big log again)
    const ChatQuery q = query();
    bool ok = false;
    const QList<ChatEntry> rows = db->page(q, kPage, shown_.isEmpty() ? nullptr : &shown_.last(), &ok);
    addRows(rows);
    more_->setEnabled(rows.size() == kPage);
    if (!ok) {
        status_->setText(i18n("%1 message(s) shown; the rest of the chat log could not be read (see the DOA Plugin log).").arg(shown_.size()));
        return;
    }
    const QString line = rows.size() < kPage ? i18n("%1 message(s) shown.")
                         : q.oldestFirst     ? i18n("%1 message(s) shown; Load More shows newer ones.")
                                             : i18n("%1 message(s) shown; Load More shows older ones.");
    status_->setText(line.arg(shown_.size()));
}

void ChatLogWindow::addRows(const QList<ChatEntry>& rows)
{
    for (const ChatEntry& e : rows) {
        auto* it = new QTreeWidgetItem(tree_);
        it->setText(ColTime, e.at.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        it->setText(ColServer, e.serverName);
        it->setText(ColKind, chatKindName(e.kind));
        it->setText(ColChannel, e.channelName);
        it->setText(ColFrom, e.fromNick);
        it->setText(ColTo, e.toNick);
        it->setText(ColText, chatText(e.text));
        it->setToolTip(ColText, plainToolTip(chatText(e.text)));
        it->setToolTip(ColFrom, plainToolTip(e.fromUid));
    }
    shown_ += rows;
    if (shown_.size() == rows.size())
        for (int c = 0; c < ColText; ++c)
            tree_->resizeColumnToContents(c);
}

ChatLogWindow::~ChatLogWindow()
{
    delete exportFile_;  // an unfinished export: the temporary file is removed, the target is untouched
}

void ChatLogWindow::exportTo(bool html)
{
    if (exportFile_)
        return;  // one export at a time
    QString path = exportPath_->text().trimmed();
    if (path.isEmpty())
        return;
    const QString ext = html ? QStringLiteral(".html") : QStringLiteral(".txt");
    if (!path.endsWith(ext, Qt::CaseInsensitive))
        path += ext;
    if (!QFileInfo::exists(path)) {
        startExport(path, html);
        return;
    }
    askYesNoLater(this, i18n("%1 already exists. Replace it?").arg(QDir::toNativeSeparators(path)), false, this, [this, path, html](bool yes) {
        if (yes)
            startExport(path, html);
    });
}

void ChatLogWindow::startExport(const QString& path, bool html)
{
    if (exportFile_)
        return;
    if (!ChatLoggerModule::db()) {
        status_->setText(i18n("The chat log is closed."));
        return;
    }
    // everything that matches the filters, not only the rows loaded so far; written a part at a time (exportPart)
    exportFile_ = new QSaveFile(path);
    if (!exportFile_->open(QIODevice::WriteOnly) || (html && exportFile_->write(exportHtmlHeader().toUtf8()) < 0)) {
        const QString why = exportFile_->errorString();
        endExport(i18n("Could not write %1: %2").arg(QDir::toNativeSeparators(path), why));
        return;
    }
    exportQuery_ = query();
    exportAsHtml_ = html;
    exportStarted_ = false;
    exported_ = 0;
    exportTxt_->setEnabled(false);
    exportHtml_->setEnabled(false);
    cancelExport_->show();
    status_->setText(i18n("Exporting…"));
    exportTimer_->start();
}

void ChatLogWindow::exportPart()
{
    constexpr int kPart = 2000;
    ChatLogDb* db = ChatLoggerModule::db();
    if (!exportFile_ || !db) {
        endExport(i18n("The chat log was closed; no file was written."));
        return;
    }
    bool ok = false;
    const QList<ChatEntry> rows = db->page(exportQuery_, kPart, exportStarted_ ? &exportLast_ : nullptr, &ok);
    if (!ok) {  // never half an export in the place of a whole one
        endExport(i18n("The chat log could not be read (see the DOA Plugin log); no file was written."));
        return;
    }
    const QString text = exportAsHtml_ ? exportHtmlRows(rows) : exportText(rows);
    if (exportFile_->write(text.toUtf8()) < 0) {
        endExport(i18n("Could not write %1: %2").arg(QDir::toNativeSeparators(exportFile_->fileName()), exportFile_->errorString()));
        return;
    }
    exported_ += rows.size();
    if (rows.size() == kPart) {
        exportLast_ = rows.last();
        exportStarted_ = true;
        status_->setText(i18n("Exporting… %1 message(s) so far.").arg(exported_));
        return;
    }
    const QString path = QDir::toNativeSeparators(exportFile_->fileName());
    if ((exportAsHtml_ && exportFile_->write(exportHtmlFooter().toUtf8()) < 0) || !exportFile_->commit()) {
        endExport(i18n("Could not write %1: %2").arg(path, exportFile_->errorString()));
        return;
    }
    endExport(i18n("Exported %1 message(s) to %2.").arg(exported_).arg(path));
}

void ChatLogWindow::endExport(const QString& status)
{
    exportTimer_->stop();
    delete exportFile_;  // committed, or discarded (the temporary file is removed)
    exportFile_ = nullptr;
    exportTxt_->setEnabled(true);
    exportHtml_->setEnabled(true);
    cancelExport_->hide();
    status_->setText(status);
}

}  // namespace doa
