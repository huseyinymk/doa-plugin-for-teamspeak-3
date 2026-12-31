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

#include "core/server_state.h"
#include "logic/target_selection.h"

#include <QHash>
#include <QWidget>
#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTreeWidget;
class QTreeWidgetItem;
class QTimer;
class QCloseEvent;
class QKeyEvent;

namespace doa {

// Where the picker gets its data; the real one wraps Plugin services, tests use a fake.
class IPickerSource {
  public:
    virtual ~IPickerSource() = default;
    virtual bool connected(uint64 sch) = 0;
    virtual anyID me(uint64 sch) = 0;
    virtual QList<ChannelInfo> channels(uint64 sch) = 0;
    virtual QList<ClientInfo> clients(uint64 sch) = 0;
    virtual bool isTrusted(uint64 sch, const ClientInfo& c) = 0;
    // Tells which clients are me in another of my tabs on this server (or have my identity): never targets, like "me".
    // Looking up my tabs costs something: asked once per update of the list, then used for every client of it.
    virtual std::function<bool(const ClientInfo&)> myClients(uint64 sch) = 0;
    virtual void subscribeAll(uint64 sch, std::function<void()> done) = 0;
    virtual void notify(uint64 sch, const QString& msg) = 0;  // a note in that server tab's chat
    // Another mass action is still running: Run keeps the window (and what was typed) open.
    virtual bool busy(uint64 /*sch*/) { return false; }
};

IPickerSource& pluginPickerSource();  // backed by Plugin::instance()

struct PickerOptions {
    QString title;             // window title, e.g. "Poke All Clients"
    QString description;       // line above the fields
    QString actionButtonText;  // "%1" = selected count, e.g. "Poke %1 Clients" (shown as "Poke 1 Client" for one)
    bool everyone = false;     // subscribe to all channels first
    std::function<bool(const ClientInfo&)> filter;  // null = all clients
    bool messageField = false, multiline = false, messageRequired = false;
    int messageMax = 0;  // characters, 0 = no limit (multi-line text is split automatically)
    int subjectMax = 0;  // > 0: a subject field for so many characters
    bool reasonField = false;  // max 80 characters
    bool banFields = false;
    bool closeChatTabsOption = false;
    QString confirmText;  // non-empty: Yes/No confirmation (default No); %1 = count, %2 = excluded
    bool enterRuns = false;  // Return/Enter runs the action (move pickers), except in the search field
};

struct PickerResult {
    QList<anyID> targets;
    QHash<anyID, QString> uids;   // UID of each target at the moment Run was clicked (stale-ID check)
    QHash<anyID, QString> names;  // and its nickname (for the summary)
    int excluded = 0;
    QString message, subject, reason;
    uint64 banSeconds = 0;
    bool closeChatTabs = false;
};

// Shared mass-action window (objectName doa_picker): fields on top, live client tree with check boxes.
class TargetPicker : public QWidget {
    Q_OBJECT
  public:
    // Returns nullptr (and notifies) when not connected.
    static TargetPicker* open(IPickerSource* source, uint64 sch, PickerOptions options, std::function<void(const PickerResult&)> onAccept);

    const TargetSelection& selection() const { return selection_; }

  public slots:
    void refresh();  // re-read clients (live updates); keeps manual choices
    void requestClose();  // safe while one of our modal dialogs is open

  private:
    TargetPicker(IPickerSource* source, uint64 sch, PickerOptions options, std::function<void(const PickerResult&)> onAccept);
    void buildUi();
    void closeEvent(QCloseEvent* ev) override;
    void keyPressEvent(QKeyEvent* ev) override;
    void populate();
    void rebuildTree();
    void updateState();
    void run();
    QList<TargetClient> visibleClients();  // everyone who can be a target now
    QString searchNeedle() const;
    static bool matches(const TargetClient& c, const QString& needle);  // the rows the search shows

    IPickerSource* source_;
    uint64 sch_;
    PickerOptions options_;
    std::function<void(const PickerResult&)> onAccept_;
    TargetSelection selection_;
    bool loading_ = false, rebuilding_ = false, closePending_ = false;
    int modalDepth_ = 0;
    QTimer* refreshTimer_ = nullptr;
    QString lastSignature_;

    QLineEdit* message_ = nullptr;
    QPlainTextEdit* messageMulti_ = nullptr;
    QLabel* messageCounter_ = nullptr;
    QLineEdit* subject_ = nullptr;
    QLineEdit* reason_ = nullptr;
    QLabel* reasonCounter_ = nullptr;
    QSpinBox* banAmount_ = nullptr;
    QComboBox* banUnit_ = nullptr;
    QCheckBox* banPermanent_ = nullptr;
    QCheckBox* closeTabs_ = nullptr;
    QLineEdit* search_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* counter_ = nullptr;
    QPushButton* run_ = nullptr;
};

}  // namespace doa
