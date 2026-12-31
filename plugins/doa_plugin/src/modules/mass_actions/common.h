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

#include "core/action_queue.h"
#include "ui/target_picker.h"

#include <QList>
#include <QPointer>
#include <QString>
#include <functional>
#include <optional>

class QTabWidget;

namespace doa {
class Module;
}

namespace doa::mass {

// Builds one step per target with send(target, returnCode) and starts the shared queue
// (paced when Flood Protection is on). Returns false (and tells the user) if another action runs. send() may return
// kStepSkipped (someone who left is skipped before it is asked).
// `done` runs once when this action has finished (after the call returned), with this action's summary.
bool runForTargets(uint64 sch, const QString& title, const PickerResult& r, const std::function<unsigned(anyID, const QByteArray&)>& send,
                   std::function<void(const ActionSummary&)> done = {});
bool runSteps(uint64 sch, const QString& title, QList<ActionStep> steps, int excluded, std::function<void(const ActionSummary&)> done = {});
// A mass action (the queue or Message All Channels) is running or being prepared (Reservation): only one at a time.
bool massActionBusy();
// The same; tells the user when it is.
bool refuseWhileBusy(uint64 sch);

// Holds the place of a mass action that is still being prepared (the ban list is read, the channel backup completes):
// no other one starts meanwhile, and "Cancel Running Action" ends it. Kept by the callbacks that will start the action
// (shared_ptr); freed with them when they are dropped.
class Reservation : public QObject {
  public:
    // `title` is named in the note when the user cancels (empty: whoever holds it says it).
    Reservation(uint64 sch, const QString& title);
    ~Reservation() override { release(); }
    void release();  // right before the action starts
    bool cancelled() const { return cancelled_; }
    static bool active() { return count_ > 0; }

  private:
    static inline int count_ = 0;
    bool held_ = true, cancelled_ = false;
};

// The Mass Actions module (set while it exists). Callbacks that run later (picker, Message All Channels, ban lists)
// go through guarded(): CrashGuard on behalf of that module; false if it failed or the module is disabled.
void setMassModule(Module* m);
bool guarded(const char* what, const std::function<void()>& fn);

// Opens the picker with the plugin's data source.
void pick(uint64 sch, PickerOptions o, std::function<void(const PickerResult&)> onAccept);

QString nick(uint64 sch, anyID id);
// The nickname a target had when Run was clicked (the ID may belong to someone else by now).
QString targetName(uint64 sch, const PickerResult& r, anyID id);

// False if the client left or the client ID now belongs to someone else (UID captured when Run was clicked).
bool stillSameClient(uint64 sch, anyID id, const QString& uidAtRun);
// The same for a kick from a channel: false too when they have left that channel. With Flood Protection a step may come
// long after Run, and the server kicks from whatever channel they are in by then.
bool stillInChannel(uint64 sch, anyID id, const QString& uidAtRun, uint64 channel);
// The tab is (still) connected to this server. Asked again after every dialog: channel and group ids belong to it.
bool onServer(uint64 sch, const QString& serverUid);

// The password for moving somebody into `channel`: asked for when it has one ("" = none needed). nullopt: cancelled, or
// the connection changed meanwhile (said in the chat).
std::optional<QString> passwordForMove(uint64 sch, uint64 channel, const QString& title);
uint64 currentSch();

// Chat tab helpers (Qt UI of TeamSpeak; best effort).
// The chat tabs of tab `sch` while it is the shown server tab (TeamSpeak shows one chat widget per server tab);
// null otherwise. Taken when an action starts, so closing later never touches another server's chat.
QPointer<QTabWidget> chatTabsOf(uint64 sch);
int closeNewChatTabs(QTabWidget* tabs, int fromIndex, const QStringList& nicknames);  // returns how many were closed

}  // namespace doa::mass
