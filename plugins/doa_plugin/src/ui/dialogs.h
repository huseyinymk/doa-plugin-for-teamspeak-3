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
#pragma once

#include <QPointer>
#include <QDialog>
#include <QString>
#include <functional>
#include <optional>

class QDialog;
class QMenu;
class QObject;
class QWidget;

namespace doa {

// A modal dialog of DOA's. On the heap: plugin shutdown deletes every open DOA window, also one whose exec() is running.
class ModalDialog {
  public:
    explicit ModalDialog(QWidget* parent) : d_(new QDialog(parent)) {}
    ~ModalDialog() { delete d_.data(); }
    ModalDialog(const ModalDialog&) = delete;
    ModalDialog& operator=(const ModalDialog&) = delete;
    QDialog& dialog() { return *d_; }
    // true: accepted. false: cancelled, or deleted while it ran (then its widgets and perhaps its parent are gone too)
    bool run()
    {
        const bool accepted = d_->exec() == QDialog::Accepted;
        return accepted && d_;
    }

  private:
    QPointer<QDialog> d_;
};

// All buttons have explicit texts in the chosen language (Qt's standard labels follow the Windows language).
void infoBox(QWidget* parent, const QString& text);
void warningBox(QWidget* parent, const QString& text);
bool askYesNo(QWidget* parent, const QString& text, bool defaultYes = false);

// Kick/ban confirmation: Yes/No, default button No (objectName doa_confirm; buttons "yes"/"no").
bool confirmDangerous(QWidget* parent, const QString& text);
// Typed confirmation: the user must type `word` (objectName doa_confirm_typed; field "word", buttons "ok"/"cancel").
bool confirmTyped(QWidget* parent, const QString& text, const QString& word = QStringLiteral("DELETE"));
// The file dialogs of Windows. "" = cancelled, or deleted while open (plugin shutdown: then `parent` is gone too).
// `start`: a folder, or the file suggested.
QString askSaveFile(QWidget* parent, const QString& title, const QString& start, const QString& filter, bool confirmOverwrite = true);
QString askOpenFile(QWidget* parent, const QString& title, const QString& start, const QString& filter);

// Shows a window in front of the others, also one that was minimized.
void showInFront(QWidget* window);

// Puts text on the clipboard as a deep copy: the clipboard outlives the plugin DLL, so its data must never share a
// string literal of this DLL (same crash class as the font cache).
void setClipboardText(const QString& text);

// Channel password prompt (objectName doa_password; field "password"). nullopt = cancelled; "" allowed.
// `prompt` (optional, %1 = channel name) replaces the default text, which is about joining.
std::optional<QString> askPassword(QWidget* parent, const QString& channelName, const QString& prompt = QString());

// One line of text (field "text", buttons "ok"/"cancel"). nullopt = cancelled.
std::optional<QString> askText(QWidget* parent, const QString& objectName, const QString& prompt, const QString& initial);

// Non-blocking forms, for questions DOA asks unasked (from a timer or an event): the dialog opens (modal to its
// window, no nested event loop) and the call returns at once. `done` gets the answer (closing the window = No /
// cancelled), only while `context` lives; the dialog deletes itself. Plugin shutdown closes it like any DOA window.
QDialog* askYesNoLater(QWidget* parent, const QString& text, bool defaultYes, QObject* context, std::function<void(bool)> done);
QDialog* askPasswordLater(QWidget* parent, const QString& channelName, QObject* context, std::function<void(std::optional<QString>)> done);

// "Link change detected": a link of the project (logic/project_link.h) leads to another address than the known one
// (objectName doa_link_moved; buttons "more", "cancel", "confirm"). Only the expected address can be opened from it.
QDialog* askMovedLinkLater(QWidget* parent, const QString& expected, const QString& offered, QObject* context, std::function<void(bool confirmed)> done);

// Qt's standard context menus (edit fields, multi-line text, spin boxes, scroll bars) follow the Windows language,
// because TeamSpeak loads Qt's translations. In DOA's own windows (objectName "doa_…") this puts the texts of the
// chosen language there. Returns false (and changes nothing) for any other menu. Called when a menu is about to show.
bool translateStandardMenu(QMenu* menu);

}  // namespace doa
