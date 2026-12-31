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
#include "ui/dialogs.h"

#include "logic/i18n.h"
#include "ui/settings_window.h"

#include <QAbstractSpinBox>
#include <QAction>
#include <QClipboard>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHash>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QStyle>
#include <QTextEdit>
#include <QVBoxLayout>
#include <algorithm>

namespace doa {
namespace {
QWidget* parentOr(QWidget* p) { return p ? p : mainWindowWidget(); }

// Own message dialog instead of QMessageBox: buttons in the chosen language, stable objectNames for tests/automation,
// and it also works on Qt's offscreen platform (QMessageBox crashes there in showEvent). On the heap: the caller runs
// it (exec) or opens it (open).
QDialog* makeBox(QWidget* parent, QStyle::StandardPixmap icon, const QString& text, bool yesNo, bool defaultYes, const QString& objectName)
{
    auto* d = new QDialog(parentOr(parent));
    d->setObjectName(objectName);
    d->setWindowTitle(QStringLiteral("DOA Plugin"));
    auto* iconLabel = new QLabel(d);
    iconLabel->setPixmap(d->style()->standardIcon(icon).pixmap(32, 32));
    auto* label = new QLabel(text, d);
    label->setObjectName(QStringLiteral("text"));
    label->setTextFormat(Qt::PlainText);  // names from the server ("<b>x") are no markup
    label->setWordWrap(true);
    label->setMinimumWidth(text.size() > 300 ? std::max(320, d->fontMetrics().averageCharWidth() * 70) : 320);  // a long text would become a tall, narrow window
    auto* buttons = new QDialogButtonBox(d);
    if (yesNo) {
        QPushButton* yes = buttons->addButton(i18n("Yes"), QDialogButtonBox::AcceptRole);
        QPushButton* no = buttons->addButton(i18n("No"), QDialogButtonBox::RejectRole);
        yes->setObjectName(QStringLiteral("yes"));
        no->setObjectName(QStringLiteral("no"));
        (defaultYes ? yes : no)->setDefault(true);
        (defaultYes ? yes : no)->setFocus();
    } else {
        QPushButton* ok = buttons->addButton(i18n("OK"), QDialogButtonBox::AcceptRole);
        ok->setObjectName(QStringLiteral("ok"));
        ok->setDefault(true);
    }
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* row = new QHBoxLayout;
    row->addWidget(iconLabel, 0, Qt::AlignTop);
    row->addWidget(label, 1);
    auto* l = new QVBoxLayout(d);
    l->addLayout(row);
    l->addWidget(buttons);
    return d;
}

// Runs a heap dialog modally and deletes it (a QPointer: plugin shutdown may have deleted it meanwhile).
bool execAndDelete(QDialog* dialog)
{
    QPointer<QDialog> d = dialog;
    const bool accepted = d->exec() == QDialog::Accepted;  // closing the window (Esc / X) counts as No
    delete d.data();
    return accepted;
}

int box(QWidget* parent, QStyle::StandardPixmap icon, const QString& text, bool yesNo, bool defaultYes, const QString& objectName)
{
    return execAndDelete(makeBox(parent, icon, text, yesNo, defaultYes, objectName)) ? 1 : 0;
}

QDialog* makePasswordDialog(QWidget* parent, const QString& channelName, const QString& prompt)
{
    auto* d = new QDialog(parentOr(parent));
    d->setObjectName(QStringLiteral("doa_password"));
    d->setWindowTitle(QStringLiteral("DOA Plugin"));
    auto* label = new QLabel(prompt.isEmpty() ? i18n("Channel \"%1\" has a password.\nEnter it (leave empty if your permissions let you skip it):").arg(channelName)
                                              : prompt.arg(channelName),
                             d);
    label->setTextFormat(Qt::PlainText);  // a channel name like "<b>x" is no markup
    auto* edit = new QLineEdit(d);
    edit->setObjectName(QStringLiteral("password"));
    edit->setEchoMode(QLineEdit::Password);
    auto* buttons = new QDialogButtonBox(d);
    QPushButton* ok = buttons->addButton(i18n("OK"), QDialogButtonBox::AcceptRole);
    QPushButton* cancel = buttons->addButton(i18n("Cancel"), QDialogButtonBox::RejectRole);
    ok->setObjectName(QStringLiteral("ok"));
    cancel->setObjectName(QStringLiteral("cancel"));
    ok->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* l = new QVBoxLayout(d);
    l->addWidget(label);
    l->addWidget(edit);
    l->addWidget(buttons);
    return d;
}

// QFileDialog's own static functions keep the dialog on the stack: plugin shutdown deletes its parent and with it the dialog.
QString askFile(QWidget* parent, QFileDialog::AcceptMode mode, const QString& title, const QString& start, const QString& filter, bool confirmOverwrite)
{
    const QFileInfo suggested(start);
    const QPointer<QFileDialog> d = new QFileDialog(parentOr(parent), title);
    d->setObjectName(QStringLiteral("doa_file"));
    d->setAcceptMode(mode);
    d->setFileMode(mode == QFileDialog::AcceptOpen ? QFileDialog::ExistingFile : QFileDialog::AnyFile);
    d->setSupportedSchemes({QStringLiteral("file")});
    d->setOption(QFileDialog::DontConfirmOverwrite, !confirmOverwrite);
    if (!filter.isEmpty())
        d->setNameFilter(filter);
    if (suggested.isDir()) {
        d->setDirectory(start);
    } else if (!start.isEmpty()) {
        d->setDirectory(suggested.absolutePath());
        d->selectFile(suggested.fileName());
    }
    const bool accepted = d->exec() == QDialog::Accepted;
    const QString path = accepted && d ? d->selectedFiles().value(0) : QString();
    delete d.data();
    return path;
}

// Opens a heap dialog without a nested event loop; `onFinished` runs once (only while `context` lives).
void openLater(QDialog* d, QObject* context, std::function<void(int)> onFinished)
{
    d->setAttribute(Qt::WA_DeleteOnClose);
    QObject::connect(d, &QDialog::finished, context ? context : d, [fn = std::move(onFinished)](int result) {
        if (fn)
            fn(result);
    });
    d->open();
}
}  // namespace

void infoBox(QWidget* parent, const QString& text) { box(parent, QStyle::SP_MessageBoxInformation, text, false, false, QStringLiteral("doa_info")); }
void warningBox(QWidget* parent, const QString& text) { box(parent, QStyle::SP_MessageBoxWarning, text, false, false, QStringLiteral("doa_warning")); }
bool askYesNo(QWidget* parent, const QString& text, bool defaultYes)
{
    return box(parent, QStyle::SP_MessageBoxQuestion, text, true, defaultYes, QStringLiteral("doa_question")) == 1;
}
bool confirmDangerous(QWidget* parent, const QString& text)
{
    return box(parent, QStyle::SP_MessageBoxWarning, text, true, false, QStringLiteral("doa_confirm")) == 1;
}

bool confirmTyped(QWidget* parent, const QString& text, const QString& word)
{
    // on the heap: plugin shutdown deletes every open DOA window, also this one while it runs
    const QPointer<QDialog> d = new QDialog(parentOr(parent));
    d->setObjectName(QStringLiteral("doa_confirm_typed"));
    d->setWindowTitle(QStringLiteral("DOA Plugin"));
    auto* label = new QLabel(text + QStringLiteral("\n\n") + i18n("Type %1 to confirm:").arg(word), d);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    auto* edit = new QLineEdit(d);
    edit->setObjectName(QStringLiteral("word"));
    auto* buttons = new QDialogButtonBox(d);
    QPushButton* ok = buttons->addButton(i18n("OK"), QDialogButtonBox::AcceptRole);
    QPushButton* cancel = buttons->addButton(i18n("Cancel"), QDialogButtonBox::RejectRole);
    ok->setObjectName(QStringLiteral("ok"));
    cancel->setObjectName(QStringLiteral("cancel"));
    ok->setEnabled(false);
    cancel->setDefault(true);
    QObject::connect(edit, &QLineEdit::textChanged, ok, [ok, cancel, word](const QString& t) {
        ok->setEnabled(t == word);
        (t == word ? ok : cancel)->setDefault(true);
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* l = new QVBoxLayout(d);
    l->addWidget(label);
    l->addWidget(edit);
    l->addWidget(buttons);
    const bool confirmed = d->exec() == QDialog::Accepted && d && edit->text() == word;
    delete d.data();
    return confirmed;
}

QString askSaveFile(QWidget* parent, const QString& title, const QString& start, const QString& filter, bool confirmOverwrite)
{
    return askFile(parent, QFileDialog::AcceptSave, title, start, filter, confirmOverwrite);
}

QString askOpenFile(QWidget* parent, const QString& title, const QString& start, const QString& filter)
{
    return askFile(parent, QFileDialog::AcceptOpen, title, start, filter, true);
}

void showInFront(QWidget* window)
{
    window->setWindowState(window->windowState() & ~Qt::WindowMinimized);
    window->show();
    window->raise();
    window->activateWindow();
}

void setClipboardText(const QString& text)
{
    QGuiApplication::clipboard()->setText(QString(text.constData(), text.size()));  // always a new heap copy
}

std::optional<QString> askPassword(QWidget* parent, const QString& channelName, const QString& prompt)
{
    QPointer<QDialog> d = makePasswordDialog(parent, channelName, prompt);
    const bool accepted = d->exec() == QDialog::Accepted;
    std::optional<QString> out;
    if (accepted && d)
        out = d->findChild<QLineEdit*>(QStringLiteral("password"))->text();
    delete d.data();
    return out;
}

QDialog* askYesNoLater(QWidget* parent, const QString& text, bool defaultYes, QObject* context, std::function<void(bool)> done)
{
    QDialog* d = makeBox(parent, QStyle::SP_MessageBoxQuestion, text, true, defaultYes, QStringLiteral("doa_question"));
    openLater(d, context, [done = std::move(done)](int result) {
        if (done)
            done(result == QDialog::Accepted);
    });
    return d;
}

QDialog* askPasswordLater(QWidget* parent, const QString& channelName, QObject* context, std::function<void(std::optional<QString>)> done)
{
    QDialog* d = makePasswordDialog(parent, channelName, QString());
    QLineEdit* edit = d->findChild<QLineEdit*>(QStringLiteral("password"));
    openLater(d, context, [edit, done = std::move(done)](int result) {
        // the dialog (and its field) still lives here: finished is emitted before the deferred delete
        if (done)
            done(result == QDialog::Accepted ? std::optional<QString>(edit->text()) : std::nullopt);
    });
    return d;
}

namespace {
// Green: a changed address is nothing wrong by itself.
QPixmap greenMark(int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 24., size / 24.);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x1E, 0x9E, 0x45));
    p.drawEllipse(QRectF(1, 1, 22, 22));
    p.setBrush(Qt::white);
    p.drawRoundedRect(QRectF(10.7, 5.6, 2.6, 8.6), 1.3, 1.3);
    p.drawEllipse(QRectF(10.5, 15.9, 3, 3));
    return pm;
}

// An address reads from left to right in every language. A long one may break anywhere, so it never widens the window.
QLabel* addressLabel(const QString& address, bool opens, QWidget* parent)
{
    QString shown = address;
    if (shown.size() > 60)
        for (int i = shown.size() - 1; i > 0; --i)
            shown.insert(i, QChar(0x200B));  // zero width space
    shown = shown.toHtmlEscaped();
    auto* l = new QLabel(opens ? QStringLiteral("<a href=\"%1\">%2</a>").arg(address.toHtmlEscaped(), shown) : shown, parent);
    l->setTextFormat(Qt::RichText);
    l->setLayoutDirection(Qt::LeftToRight);
    l->setAlignment((rightToLeft() ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute | Qt::AlignTop);
    l->setWordWrap(true);
    l->setOpenExternalLinks(opens);
    l->setAccessibleName(address);
    return l;
}
}  // namespace

QDialog* askMovedLinkLater(QWidget* parent, const QString& expected, const QString& offered, QObject* context, std::function<void(bool)> done)
{
    auto* d = new QDialog(parentOr(parent));
    d->setObjectName(QStringLiteral("doa_link_moved"));
    d->setWindowTitle(QStringLiteral("DOA Plugin"));
    d->setMinimumWidth(d->fontMetrics().averageCharWidth() * 80);

    auto* mark = new QLabel(d);
    mark->setPixmap(greenMark(d->fontMetrics().height() * 3 / 2));
    auto* title = new QLabel(QStringLiteral("<b>%1</b>").arg(i18n("Link change detected")), d);
    title->setObjectName(QStringLiteral("title"));
    auto* head = new QHBoxLayout;
    head->addWidget(mark);
    head->addWidget(title, 1);

    QLabel* expectedLabel = addressLabel(expected, true, d);
    expectedLabel->setObjectName(QStringLiteral("expected"));
    QLabel* offeredLabel = addressLabel(offered, false, d);
    offeredLabel->setObjectName(QStringLiteral("offered"));
    auto* addresses = new QGridLayout;
    addresses->setColumnStretch(1, 1);
    addresses->addWidget(new QLabel(i18n("Expected address:"), d), 0, 0, Qt::AlignTop);
    addresses->addWidget(expectedLabel, 0, 1);
    addresses->addWidget(new QLabel(i18n("Address from the server:"), d), 1, 0, Qt::AlignTop);
    addresses->addWidget(offeredLabel, 1, 1);

    auto* advice = new QLabel(i18n("Open the expected address first. If it does not open, or takes you to the second one, the link has really moved. "
                                   "If it still opens the project's own page, do not confirm."),
                              d);
    advice->setWordWrap(true);

    auto* more = new QPushButton(i18n("More info"), d);
    more->setObjectName(QStringLiteral("more"));
    more->setAutoDefault(false);
    auto* cancel = new QPushButton(i18n("Cancel"), d);
    cancel->setObjectName(QStringLiteral("cancel"));
    cancel->setDefault(true);
    auto* confirm = new QPushButton(i18n("Confirm"), d);
    confirm->setObjectName(QStringLiteral("confirm"));
    confirm->setAutoDefault(false);
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(more);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(confirm);
    QObject::connect(cancel, &QPushButton::clicked, d, &QDialog::reject);
    QObject::connect(confirm, &QPushButton::clicked, d, &QDialog::accept);
    QObject::connect(more, &QPushButton::clicked, d, [d] {
        infoBox(d, i18n("The links in my projects are first asked of my own domain, yamakoglu.com. When an address changes, I can correct the link without "
                        "publishing a new version.\n\nNormally my server answers with the expected address, and the page opens at once. If my user name changes, "
                        "or the repository moves or is closed, I enter the new address on my server. The version you have does not know that address, so it asks "
                        "you. A new address is not opened before you confirm it.") +
                       QString::fromUtf8("\n\nHüseyin Yamakoğlu"));
    });

    auto* l = new QVBoxLayout(d);
    const int gap = d->fontMetrics().height() / 2;
    l->addLayout(head);
    l->addSpacing(gap);
    l->addLayout(addresses);
    l->addSpacing(gap);
    l->addWidget(advice);
    l->addSpacing(gap);
    l->addLayout(buttons);
    cancel->setFocus();
    l->activate();
    d->resize(d->minimumWidth(), l->heightForWidth(d->minimumWidth()));  // Qt guesses the height of wrapped texts by a narrower window
    openLater(d, context, [done = std::move(done)](int result) { done(result == QDialog::Accepted); });
    return d;
}

}  // namespace doa

namespace doa {

std::optional<QString> askText(QWidget* parent, const QString& objectName, const QString& prompt, const QString& initial)
{
    const QPointer<QDialog> d = new QDialog(parentOr(parent));  // on the heap, like the others
    d->setObjectName(objectName);
    d->setWindowTitle(QStringLiteral("DOA Plugin"));
    auto* label = new QLabel(prompt, d);
    label->setTextFormat(Qt::PlainText);
    auto* edit = new QLineEdit(initial, d);
    edit->setObjectName(QStringLiteral("text"));
    edit->selectAll();
    auto* buttons = new QDialogButtonBox(d);
    QPushButton* ok = buttons->addButton(i18n("OK"), QDialogButtonBox::AcceptRole);
    QPushButton* cancel = buttons->addButton(i18n("Cancel"), QDialogButtonBox::RejectRole);
    ok->setObjectName(QStringLiteral("ok"));
    cancel->setObjectName(QStringLiteral("cancel"));
    ok->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::accepted, d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, d, &QDialog::reject);
    auto* l = new QVBoxLayout(d);
    l->addWidget(label);
    l->addWidget(edit);
    l->addWidget(buttons);
    std::optional<QString> text;
    if (d->exec() == QDialog::Accepted && d)
        text = edit->text();
    delete d.data();
    return text;
}

}  // namespace doa

namespace doa {

namespace {
// Qt's standard context menus follow the Windows language: its texts, by translation context, and what DOA shows instead.
QHash<QString, QString> standardMenuTexts()
{
    struct Source {
        const char* context;
        const char* text;
    };
#define QT_TEXT(text) text  // (scripts/update-translations.ps1 finds these)
    static const Source sources[] = {
        {"QLineEdit", QT_TEXT("&Undo")},          {"QLineEdit", QT_TEXT("&Redo")},          {"QLineEdit", QT_TEXT("Cu&t")},
        {"QLineEdit", QT_TEXT("&Copy")},          {"QLineEdit", QT_TEXT("&Paste")},         {"QLineEdit", QT_TEXT("Delete")},
        {"QLineEdit", QT_TEXT("Select All")},     {"QWidgetTextControl", QT_TEXT("&Undo")}, {"QWidgetTextControl", QT_TEXT("&Redo")},
        {"QWidgetTextControl", QT_TEXT("Cu&t")},  {"QWidgetTextControl", QT_TEXT("&Copy")}, {"QWidgetTextControl", QT_TEXT("Copy &Link Location")},
        {"QWidgetTextControl", QT_TEXT("&Paste")}, {"QWidgetTextControl", QT_TEXT("Delete")}, {"QWidgetTextControl", QT_TEXT("Select All")},
        {"QAbstractSpinBox", QT_TEXT("&Select All")}, {"QAbstractSpinBox", QT_TEXT("&Step up")}, {"QAbstractSpinBox", QT_TEXT("Step &down")},
        {"QScrollBar", QT_TEXT("Scroll here")},   {"QScrollBar", QT_TEXT("Left edge")},     {"QScrollBar", QT_TEXT("Top")},
        {"QScrollBar", QT_TEXT("Right edge")},    {"QScrollBar", QT_TEXT("Bottom")},        {"QScrollBar", QT_TEXT("Page left")},
        {"QScrollBar", QT_TEXT("Page up")},       {"QScrollBar", QT_TEXT("Page right")},    {"QScrollBar", QT_TEXT("Page down")},
        {"QScrollBar", QT_TEXT("Scroll left")},   {"QScrollBar", QT_TEXT("Scroll up")},     {"QScrollBar", QT_TEXT("Scroll right")},
        {"QScrollBar", QT_TEXT("Scroll down")},
    };
#undef QT_TEXT
    QHash<QString, QString> texts;
    for (const Source& s : sources) {
        const QString translated = QCoreApplication::translate(s.context, s.text);
        if (!texts.contains(translated))
            texts.insert(translated, i18n(s.text));
    }
    return texts;
}

bool isStandardMenuOwner(QWidget* w)
{
    return qobject_cast<QLineEdit*>(w) || qobject_cast<QTextEdit*>(w) || qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QAbstractSpinBox*>(w) ||
           qobject_cast<QScrollBar*>(w);
}
}  // namespace

bool translateStandardMenu(QMenu* menu)
{
    QWidget* owner = menu ? menu->parentWidget() : nullptr;
    if (!owner || !owner->window()->objectName().startsWith(QLatin1String("doa_")))
        return false;
    // Qt names the menu of an edit field "qt_edit_menu" (also a spin box's, which is its field's); multi-line text and
    // scroll bars create theirs as a child of the widget (or of its viewport).
    bool standard = menu->objectName() == QLatin1String("qt_edit_menu");
    QWidget* w = owner;
    for (int depth = 0; !standard && w && depth < 2; ++depth, w = w->parentWidget())
        standard = isStandardMenuOwner(w);
    if (!standard)
        return false;
    const QHash<QString, QString> texts = standardMenuTexts();
    for (QAction* a : menu->actions()) {
        if (a->isSeparator())
            continue;
        const QString text = a->text();
        const int tab = text.indexOf(QLatin1Char('\t'));
        const QString label = tab < 0 ? text : text.left(tab);
        const auto it = texts.constFind(label);
        if (it == texts.cend())
            continue;
        QString shortcut;
        if (tab >= 0) {
            // the shortcut is shown in "native" (translated) text: read it back and write it in English
            shortcut = text.mid(tab + 1);
            const QKeySequence keys = QKeySequence::fromString(shortcut, QKeySequence::NativeText);
            if (!keys.isEmpty())
                shortcut = keys.toString(QKeySequence::PortableText);
            shortcut.prepend(QLatin1Char('\t'));
        }
        if (it.value() + shortcut != text)
            a->setText(it.value() + shortcut);
    }
    return true;
}

}  // namespace doa
