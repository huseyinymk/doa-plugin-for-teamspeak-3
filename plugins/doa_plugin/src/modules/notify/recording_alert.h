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

#include "core/module.h"
#include "logic/protection/configs.h"
#include "logic/protection/scope.h"

#include <QHash>
#include <QPair>
#include <QSet>

namespace doa {

// Recording Alert settings (global "recordingAlert").
struct RecordingConfig {
    bool enabled = true;      // the announcements (chat line, sound, notification, message to the recorder)
    bool wholeServer = false;  // false: only recorders in my channel
    ServerScope scope;
    bool chatLine = true, sound = false, tray = false;  // TeamSpeak has its own recording sound
    NotifyAction notifyRecorder;  // poke/message the recorder (once per 60 s per client)
    bool muteMic = false;         // while someone in my channel records; also without the announcements
    bool notifyStop = true;
    bool exemptTrusted = false;

    static RecordingConfig load();
    void save() const;
};

// Recording Alert: watches CLIENT_IS_RECORDING of the clients I can see.
class RecordingAlertModule : public Module {
    Q_OBJECT
  public:
    QString id() const override { return QStringLiteral("recording_alert"); }
    void init() override;
    QList<MenuItemSpec> menuItems() override;
    void onConnectStatusChange(uint64 sch, int status, unsigned error) override;
    void onClientUpdated(uint64 sch, anyID client) override;
    void onClientMove(const ClientMoveEvent& ev) override;

  private:
    bool announces(uint64 sch) const;  // "Tell me when someone starts recording" is on for this server
    void scan(uint64 sch);             // everyone visible, after connecting: someone may already be recording
    // The same at init, without announcing: the plugin was enabled (or reloaded) while they record.
    void rememberRecorders(uint64 sch);
    void check(uint64 sch, anyID client, bool fromMove);
    bool alertsFirst(uint64 sch, anyID client) const;  // the first of my tabs on that server that this recorder concerns
    void alert(uint64 sch, anyID client, bool started);
    void updateMic(uint64 sch);

    RecordingConfig config_;
    QSet<QPair<uint64, anyID>> recording_;   // clients I know are recording
    QHash<QString, qint64> lastPoke_;        // recorder UID -> time of the last poke/message
    QHash<uint64, int> lastCount_;           // recorders in my channel at the last check, per tab (0 while the option is off)
    QHash<uint64, int> connection_;          // counts a tab's connections: a scan planned for an earlier one is dropped
    // Tabs that lost their connection while DOA held the microphone: until the scan after the reconnect a live
    // microphone is the new connection's doing, not a manual unmute (Away puts its mute back meanwhile).
    QSet<uint64> awaitingScan_;
};

}  // namespace doa
