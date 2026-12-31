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
#include "test_registry.h"

#include "core/action_queue.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QtTest>
#include <stdexcept>

using doa::ActionQueue;
using doa::ActionStep;
using doa::ActionSummary;
using doa::ServerErrorEvent;

namespace {

// Records what was sent; the test answers each return code explicitly.
struct Harness {
    int rcCounter = 0;
    QList<QByteArray> sent;  // return codes in send order
    QStringList labels;
    QList<qint64> sendTimes;
    QElapsedTimer clock;
    ActionQueue queue{[this] { return QByteArray("rc") + QByteArray::number(++rcCounter); }};

    Harness()
    {
        clock.start();
        qRegisterMetaType<ActionSummary>();  // for QSignalSpy (the plugin itself never queues the summary)
    }

    QList<ActionStep> steps(const QStringList& names, unsigned localError = ERROR_ok)
    {
        QList<ActionStep> out;
        for (const QString& n : names)
            out.append({n, [this, n, localError](const QByteArray& rc) {
                            sent.append(rc);
                            labels.append(n);
                            sendTimes.append(clock.elapsed());
                            return localError;
                        }});
        return out;
    }

    void answer(const QByteArray& rc, unsigned error = ERROR_ok, const QString& msg = QStringLiteral("ok"))
    {
        QVERIFY(queue.onServerError(ServerErrorEvent{1, error, msg, QString::fromUtf8(rc), {}, 0}));
    }
};

ActionSummary lastSummary(QSignalSpy& spy) { return spy.last().first().value<ActionSummary>(); }

}  // namespace

class ActionQueueTests : public QObject {
    Q_OBJECT
  private slots:
    void immediateSendsAllAtOnce()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A", "B", "C"}), false, 300, 0));
        QCOMPARE(h.sent.size(), 3);
        for (const auto& rc : h.sent)
            h.answer(rc);
        QCOMPARE(spy.size(), 1);
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.ok, 3);
        QCOMPARE(s.failed, 0);
        QVERIFY(!h.queue.running());
    }

    void pacedRespectsInterval()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B", "C"}), true, 300, 0));
        QCOMPARE(h.sent.size(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(h.sent.size(), 3, 3000);
        QVERIFY(h.sendTimes.last() - h.sendTimes.first() >= 590);
        for (const auto& rc : h.sent)
            h.answer(rc);
        QCOMPARE(spy.size(), 1);
    }

    void floodErrorRetriesSameStep()
    {
        Harness h;
        h.queue.setFloodRetryDelayMs(50);
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Kick", h.steps({"A"}), false, 300, 0));
        h.answer(h.sent.first(), ERROR_client_is_flooding, "client is flooding");
        QTRY_COMPARE_WITH_TIMEOUT(h.sent.size(), 2, 2000);
        QCOMPARE(h.labels, (QStringList{"A", "A"}));
        h.answer(h.sent.last());
        QCOMPARE(spy.size(), 1);
        QCOMPARE(lastSummary(spy).ok, 1);
    }

    void summaryGroupsFailuresByError()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Ban", h.steps({"A", "B", "C"}), false, 300, 2));
        h.answer(h.sent[0]);
        h.answer(h.sent[1], ERROR_permissions_client_insufficient, "insufficient client permissions");
        h.answer(h.sent[2], ERROR_permissions_client_insufficient, "insufficient client permissions");
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.ok, 1);
        QCOMPARE(s.failed, 2);
        QCOMPARE(s.excluded, 2);
        QCOMPARE(s.failuresByError.value("insufficient client permissions"), (QStringList{"B", "C"}));
        const QString text = s.format();
        QVERIFY(text.contains("Ban: 1 succeeded, 2 failed, 2 excluded"));
        QVERIFY(text.contains("insufficient client permissions: B, C"));
    }

    void localErrorCountsAsFailed()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A"}, ERROR_client_invalid_id), false, 300, 0));
        QTRY_COMPARE(spy.size(), 1);
        QCOMPARE(lastSummary(spy).failed, 1);
    }

    void cancelStopsRemaining()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B", "C"}), true, 300, 0));
        QCOMPARE(h.sent.size(), 1);
        h.queue.cancel();
        h.answer(h.sent.first());
        QCOMPARE(spy.size(), 1);
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.ok, 1);
        QCOMPARE(s.cancelled, 2);
        QCOMPARE(h.sent.size(), 1);
    }

    void timeoutCountsAsFailed()
    {
        Harness h;
        h.queue.setResponseTimeoutMs(100);
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A"}), false, 300, 0));
        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 2000);
        QCOMPARE(lastSummary(spy).failed, 1);
        QVERIFY(lastSummary(spy).failuresByError.contains("no response from server"));
    }

    void secondStartWhileRunningIsRejected()
    {
        Harness h;
        QVERIFY(h.queue.start(1, "A", h.steps({"A"}), false, 300, 0));
        QVERIFY(!h.queue.start(1, "B", h.steps({"B"}), false, 300, 0));
    }

    void skippedStepCountsAsSkipped()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QList<ActionStep> steps{{"Gone", [](const QByteArray&) { return doa::kStepSkipped; }}};
        QVERIFY(h.queue.start(1, "Ban", steps, false, 300, 0));
        QTRY_COMPARE(spy.size(), 1);
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.skipped, 1);
        QCOMPARE(s.failed, 0);
        QVERIFY(s.format().contains("1 skipped"));
        QVERIFY(s.format().contains("Gone"));
    }

    void finishIsNeverInsideStart()
    {
        // everything resolved locally (all targets gone): the end comes after start() returned, so a caller that
        // listens after starting never misses it (and never catches a later, unrelated action instead)
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QList<ActionStep> steps{{"Gone", [](const QByteArray&) { return doa::kStepSkipped; }}};
        QVERIFY(h.queue.start(1, "Ban", steps, false, 300, 0));
        QCOMPARE(spy.size(), 0);
        QTRY_COMPARE(spy.size(), 1);
    }

    void doneCallbackBelongsToItsAction()
    {
        Harness h;
        QList<ActionSummary> first, second;
        QList<ActionStep> gone{{"Gone", [](const QByteArray&) { return doa::kStepSkipped; }}};
        QVERIFY(h.queue.start(7, "One", gone, false, 300, 0, [&](const ActionSummary& s) { first << s; }));
        QTRY_COMPARE(first.size(), 1);
        QCOMPARE(first.first().sch, uint64(7));  // the summary knows its server tab
        QCOMPARE(first.first().title, QString("One"));
        QVERIFY(h.queue.start(8, "Two", h.steps({"A"}), false, 300, 0, [&](const ActionSummary& s) { second << s; }));
        h.answer(h.sent.last());
        QTRY_COMPARE(second.size(), 1);
        QCOMPARE(first.size(), 1);  // not called again for the next action
        QCOMPARE(second.first().sch, uint64(8));
    }

    void floodBackoffNeverShortensTheInterval()
    {
        Harness h;
        h.queue.setFloodRetryDelayMs(50);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B"}), true, 4000, 0));
        h.answer(h.sent.first(), ERROR_client_is_flooding, "flood");
        QVERIFY(h.queue.intervalMs() >= 4000);
        h.queue.abort();
    }

    void cancelledFloodRetryIsNotSent()
    {
        Harness h;
        h.queue.setFloodRetryDelayMs(50);
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A"}), false, 300, 0));
        h.answer(h.sent.first(), ERROR_client_is_flooding, "flood");
        h.queue.cancel();
        QTRY_COMPARE(spy.size(), 1);
        QTest::qWait(150);
        QCOMPARE(h.sent.size(), 1);  // the retry was never sent
        QCOMPARE(lastSummary(spy).cancelled, 1);
    }

    void doneMayStartTheNextAction()
    {
        Harness h;
        int second = 0;
        QList<ActionStep> gone{{"Gone", [](const QByteArray&) { return doa::kStepSkipped; }}};
        QVERIFY(h.queue.start(1, "One", gone, false, 300, 0, [&](const ActionSummary&) {
            QVERIFY(h.queue.start(1, "Two", h.steps({"A"}), false, 300, 0, [&](const ActionSummary& s) { second = s.ok; }));
        }));
        QTRY_COMPARE(h.sent.size(), 1);
        h.answer(h.sent.first());
        QTRY_COMPARE(second, 1);
        QVERIFY(!h.queue.running());
    }

    void abortDropsPendingRetries()
    {
        Harness h;
        h.queue.setFloodRetryDelayMs(50);
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A"}), false, 300, 0));
        h.answer(h.sent.first(), ERROR_client_is_flooding, "flood");
        h.queue.abort();
        QTest::qWait(200);
        QCOMPARE(h.sent.size(), 1);
        // a new action afterwards is not disturbed by the old retry
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Again", h.steps({"B"}), false, 300, 0));
        h.answer(h.sent.last());
        QTRY_COMPARE(spy.size(), 1);
        QCOMPARE(lastSummary(spy).ok, 1);
    }

    void pacedFloodPausesSending()
    {
        Harness h;
        h.queue.setFloodRetryDelayMs(300);
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B", "C"}), true, 50, 0));
        QCOMPARE(h.sent.size(), 1);
        h.answer(h.sent.first(), ERROR_client_is_flooding, "client is flooding");
        const qint64 flooded = h.clock.elapsed();
        QTRY_VERIFY_WITH_TIMEOUT(h.sent.size() >= 2, 5000);
        // paused while the server reports flooding: the retry delay, not the 50 ms interval (taken from the sends
        // themselves: a busy PC cannot fail it)
        QVERIFY2(h.sendTimes.at(1) - flooded >= 250, qPrintable(QString::number(h.sendTimes.at(1) - flooded)));
        QCOMPARE(h.labels.at(1), QString("A"));  // the rejected step goes first
        QTRY_COMPARE_WITH_TIMEOUT(h.sent.size(), 4, 3000);
        for (int i = 1; i < h.sent.size(); ++i)
            h.answer(h.sent.at(i));
        QCOMPARE(spy.size(), 1);
        QCOMPARE(lastSummary(spy).ok, 3);
    }

    void abortStopsSilently()
    {
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B", "C"}), true, 50, 0));
        h.queue.abort();
        QVERIFY(!h.queue.running());
        QTest::qWait(200);
        QCOMPARE(h.sent.size(), 1);  // nothing sent after abort
        QCOMPARE(spy.size(), 0);     // no summary (TeamSpeak is shutting down)
        QVERIFY(!h.queue.onServerError(ServerErrorEvent{1, ERROR_ok, "ok", QString::fromUtf8(h.sent.first()), {}, 0}));
    }

    void stepExceptionFailsOnlyThatStep()
    {
        // a step's send runs from the pace timer or a flood retry: an exception must not reach Qt's event loop
        Harness h;
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QList<ActionStep> steps = h.steps({"A"});
        steps.append({"B", [](const QByteArray&) -> unsigned { throw std::runtime_error("step boom"); }});
        steps += h.steps({"C"});
        QVERIFY(h.queue.start(1, "Poke", steps, false, 300, 0));
        QCOMPARE(h.sent.size(), 2);
        for (const auto& rc : h.sent)
            h.answer(rc);
        QTRY_COMPARE(spy.size(), 1);
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.ok, 2);
        QCOMPARE(s.failed, 1);
        QCOMPARE(s.failuresByError.first(), QStringList{"B"});
    }

    void finishedSlotExceptionStaysInside()
    {
        // the last answer comes in TeamSpeak's callback: a listener's exception must not leave through it
        Harness h;
        int calls = 0;
        QObject::connect(&h.queue, &ActionQueue::finished, &h.queue, [&] {
            ++calls;
            throw std::runtime_error("listener boom");
        });
        QVERIFY(h.queue.start(1, "Poke", h.steps({"A"}), false, 300, 0));
        bool escaped = false;
        try {
            h.answer(h.sent.first());
        } catch (...) {
            escaped = true;
        }
        QVERIFY(!escaped);
        QCOMPARE(calls, 1);
        QVERIFY(!h.queue.running());
    }

    void disconnectEndsTheActionAtOnce()
    {
        // no 10 s wait for answers that will never come, no further sends to a closed connection
        Harness h;
        h.queue.setFloodRetryDelayMs(5000);
        QSignalSpy spy(&h.queue, &ActionQueue::finished);
        QVERIFY(h.queue.start(1, "Move", h.steps({"A", "B", "C", "D"}), true, 300, 0));
        QTRY_COMPARE(h.sent.size(), 2);
        h.answer(h.sent.at(0));                                   // A done
        h.answer(h.sent.at(1), ERROR_client_is_flooding, "flood");  // B waits for its retry
        h.queue.onDisconnected(2);  // another tab: nothing happens
        QVERIFY(h.queue.running());
        h.queue.onDisconnected(1);
        QVERIFY(!h.queue.running());
        QCOMPARE(spy.size(), 1);
        const ActionSummary s = lastSummary(spy);
        QCOMPARE(s.ok, 1);
        QCOMPARE(s.failed, 3);
        QCOMPARE(s.failuresByError.value("disconnected"), (QStringList{"B", "C", "D"}));
        QTest::qWait(150);
        QCOMPARE(h.sent.size(), 2);  // nothing more was sent
    }

    void foreignReturnCodeIgnored()
    {
        Harness h;
        QVERIFY(!h.queue.onServerError(ServerErrorEvent{1, ERROR_ok, "ok", "someone-else", {}, 0}));
    }
};
DOA_TEST(ActionQueueTests)

#include "test_action_queue.moc"
