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
#include "logic/protection/auto_pacing.h"

#include <QHash>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <functional>

namespace doa {

// A command that was not sent because its target is gone (left, moved on, client ID reused).
constexpr unsigned kAutoSkipped = 0xFFFFFF02u;

// Sends the automatic commands of the protection modules (moves, kicks, pokes, messages), per server tab:
// - paced like mass actions while Flood Protection is on (immediate otherwise);
// - after a flood error the refused command is sent again later and every later one slower (AutoPacing);
// - each command has a return code, so its failure reaches the module (one rate-limited line) instead of TeamSpeak's
//   raw error line.
// Lives under runtimeParent(): its queue and timers are gone at shutdown.
class AutoSender : public QObject {
    Q_OBJECT
  public:
    using Command = std::function<unsigned(const QByteArray& rc)>;            // local error; kAutoSkipped = not sent
    using Done = std::function<void(unsigned error, const QString& message)>;  // the server's answer (ERROR_ok = done)

    static AutoSender& instance();

    // `owner`: the module the command belongs to (dropped once it is disabled; its errors go through its CrashGuard).
    // `urgent`: ahead of the queued commands (Anti Move's return).
    void send(Module* owner, uint64 sch, Command cmd, Done done = {}, bool urgent = false);

  private:
    explicit AutoSender(QObject* parent);
    struct Job {
        QPointer<Module> owner;
        Command cmd;
        Done done;
        int floodRetries = 0;
    };
    struct Tab {
        AutoPacing pacing;
        QList<Job> queue;
        QPointer<QTimer> timer;
    };
    struct Pending {
        uint64 sch = 0;
        Job job;
    };
    void pump(uint64 sch);
    void answer(const ServerErrorEvent& ev);
    void forget(uint64 sch);
    static void finish(const Job& job, unsigned error, const QString& message);

    QHash<uint64, Tab> tabs_;
    QHash<QString, Pending> pending_;  // return code -> command waiting for the server's answer
};

}  // namespace doa
