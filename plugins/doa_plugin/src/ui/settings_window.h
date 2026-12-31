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

#include "teamspeak/public_definitions.h"

#include <QHash>
#include <QList>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <functional>

class QListWidget;
class QStackedWidget;

namespace doa {

class SettingsPage : public QWidget {
    Q_OBJECT
  public:
    using QWidget::QWidget;
    virtual void load() = 0;   // read settings into the widgets
    virtual void apply() = 0;  // write the widgets back
    // The window closes without OK (Cancel, its close button): undo anything shown but not kept. Called from
    // the window's close event, while every widget is still whole.
    virtual void cancel() {}
    // The settings changed underneath (Restore): forget unapplied edits and show the stored values again.
    virtual void reload() { load(); }
    // Channels of `serverUid` were recreated with other ids (old -> new): the ids the page holds follow, also in edits not
    // applied yet; everything else on it stays as it is. (The stored settings have been changed already.)
    virtual void channelsRecreated(const QString& /*serverUid*/, const QHash<uint64, uint64>& /*oldToNew*/) {}
};

struct PageSpec {
    QString id;
    QString title;
    std::function<SettingsPage*()> make;
};

// Single "DOA Plugin Settings" window (objectName doa_settings); every feature registers a page. List "pages": the page
// titles under headings per group ("Protection", "Notifications"…), which cannot be chosen.
class SettingsWindow : public QWidget {
    Q_OBJECT
  public:
    static void registerPage(const PageSpec& spec);
    static void unregisterPage(const QString& id);  // for tests (a probe page goes again)
    static void reloadAllPages();  // every page of the open window (after Restore)
    static void channelsRecreated(const QString& serverUid, const QHash<uint64, uint64>& oldToNew);  // the same pages
    static void showPage(const QString& id);
    static void languageChanged();  // the stored setting (after OK, Apply and Restore); an open window is opened again
    static SettingsWindow* current();  // for tests; null while closed
    static QStringList pageTitles();  // registered pages, in list order

  private:
    explicit SettingsWindow(QWidget* parent);
    void select(int index);  // a page (index in specs(), not the list's row: the list has headings too)
    void applyAll();
    void refreshPageIcons();
    void showEvent(QShowEvent* ev) override;
    void changeEvent(QEvent* ev) override;
    void closeEvent(QCloseEvent* ev) override;
    void fitTo(QWidget* page);
    static QList<PageSpec>& specs();

    QListWidget* list_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QList<SettingsPage*> pages_;  // null until first shown
    bool kept_ = false;           // closing through OK
};

QWidget* mainWindowWidget();  // TeamSpeak main window (parent for DOA windows), may be null

// Sizes a top-level DOA window to a share of the screen (TeamSpeak does no high-DPI scaling, so fixed pixel
// sizes are tiny on 4K screens).
void sizeToScreen(QWidget* w, double widthShare, double heightShare);

// Closes `w` once none of its own dialogs is open. A window closing itself (on disconnect) while one of its dialogs
// runs exec() would delete that dialog from inside its own event loop; the code waiting for its answer would go on in a
// deleted window.
void closeWhenNoDialog(QWidget* w);

}  // namespace doa
