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

#include <QHash>
#include <QList>
#include <QMap>
#include <QMetaType>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <functional>

namespace doa {

// send() may return this when the target is no longer valid (left the server or the channel, client ID reused).
constexpr unsigned kStepSkipped = 0xFFFFFF01u;

struct ActionStep {
    QString targetLabel;                                   // e.g. nickname, shown in the summary
    std::function<unsigned(const QByteArray& rc)> send;    // returns local error (ERROR_ok = request sent)
};

struct ActionSummary {
    uint64 sch = 0;  // the server tab the action ran on (its summary is printed there)
    QString title;
    int ok = 0, failed = 0, cancelled = 0, excluded = 0, skipped = 0;
    QStringList skippedTargets;
    QMap<QString, QStringList> failuresByError;
    QStringList okTargets;
    QString logLine() const;  // in English (the title and TeamSpeak's errors are as shown)
    QString format() const;  // "<title>: 12 succeeded, 2 failed, 1 excluded." + one line per error group
};

// Sends one mass action's requests; matches the server's answers by return code.
// Immediate (default) or paced (Flood Protection). A flood error re-sends the same step later.
class ActionQueue : public QObject {
    Q_OBJECT
  public:
    explicit ActionQueue(std::function<QByteArray()> makeReturnCode, QObject* parent = nullptr);

    // `done` belongs to this action only; it runs (and `finished` is emitted) after start() has returned, never
    // inside it, also when every step resolves at once.
    bool start(uint64 sch, const QString& title, QList<ActionStep> steps, bool paced, int intervalMs, int excluded,
               std::function<void(const ActionSummary&)> done = {});
    void cancel();
    void abort();  // shutdown: stop everything silently (no summary, no further requests)
    bool running() const { return running_; }
    uint64 sch() const { return summary_.sch; }  // the tab of the running (or last) action
    bool onServerError(const ServerErrorEvent& ev);  // true if the return code belongs to this queue
    // The action's tab lost its connection: what was not answered or not sent yet fails as "disconnected" and the
    // action finishes at once (no waiting for answers that will never come).
    void onDisconnected(uint64 sch);

    void setResponseTimeoutMs(int ms) { responseTimeoutMs_ = ms; }
    void setFloodRetryDelayMs(int ms) { floodRetryDelayMs_ = ms; }
    int intervalMs() const { return intervalMs_; }  // paced: the current gap (grows after a flood error, never shrinks)

  signals:
    void finished(const doa::ActionSummary& summary);

  private:
    struct Pending {
        int step = -1;
        int retries = 0;
        QTimer* timeout = nullptr;
    };
    struct Retry {
        QPointer<QTimer> timer;
        int step = -1;
    };
    void sendNext();
    void sendStep(int index, int retries);
    void resolve(const QByteArray& rc, bool ok, const QString& error, bool skipped = false);
    void fail(int step, const QString& error);
    void maybeFinish();

    std::function<QByteArray()> makeReturnCode_;
    QList<ActionStep> steps_;
    QHash<QByteArray, Pending> pending_;
    ActionSummary summary_;
    int next_ = 0;
    static constexpr int kRetrySpacingMs = 250;  // between flood retries of one action
    std::function<void(const ActionSummary&)> done_;
    QList<Retry> retries_;  // flood retries waiting for their delay
    bool paced_ = false, running_ = false, cancelled_ = false, starting_ = false;
    int intervalMs_ = 300, responseTimeoutMs_ = 10000, floodRetryDelayMs_ = 3000, retriesInFlight_ = 0, cancelledRetries_ = 0;
    QTimer pace_;
};

QString errorText(unsigned error);  // TeamSpeak's message for an error code, or "error 0x.."

}  // namespace doa

Q_DECLARE_METATYPE(doa::ActionSummary)
