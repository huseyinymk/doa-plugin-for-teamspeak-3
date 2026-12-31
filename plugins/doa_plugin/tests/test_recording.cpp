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

#include "logic/notify/recording_logic.h"

#include <QtTest>

using namespace doa;

class RecordingTests : public QObject {
    Q_OBJECT
  private slots:
    void recordingChangeAndScope()
    {
        QCOMPARE(recordingChange(false, true), RecChange::Started);
        QCOMPARE(recordingChange(true, false), RecChange::Stopped);
        QCOMPARE(recordingChange(true, true), RecChange::None);
        QCOMPARE(recordingChange(false, false), RecChange::None);
        QVERIFY(inScope(5, 5, false));   // my channel
        QVERIFY(!inScope(6, 5, false));  // another channel, scope "my channel"
        QVERIFY(inScope(6, 5, true));    // whole server
    }

    void muteOptionSwitchedOnWhileSomeoneRecords()
    {
        // someone records in my channel while "Mute my microphone" is off: nothing is remembered...
        RecMicStep s = recordingMicStep(false, 1, 0, false);
        QVERIFY(!s.acquire);
        QCOMPARE(s.seen, 0);
        // ...so switching the option on mutes at once
        s = recordingMicStep(true, 1, s.seen, false);
        QVERIFY(s.acquire);
        QCOMPARE(s.seen, 1);
    }

    void manualUnmuteWinsUntilTheRecordersChange()
    {
        // DOA muted for one recorder, the user unmuted by hand (the arbiter dropped the owner): no new mute
        RecMicStep s = recordingMicStep(true, 1, 1, false);
        QVERIFY(!s.acquire);
        // a second recorder comes: muted again
        s = recordingMicStep(true, 2, s.seen, false);
        QVERIFY(s.acquire);
        // one of the two stops while I am unmuted by hand: no new recorder, no new mute
        QVERIFY(!recordingMicStep(true, 1, 2, false).acquire);
        // nobody records any more: the mute DOA holds is given back
        s = recordingMicStep(true, 0, s.seen, true);
        QVERIFY(s.release);
        QCOMPARE(s.seen, 0);
        // the option switched off while DOA holds the microphone: given back too
        s = recordingMicStep(false, 2, 2, true);
        QVERIFY(s.release && !s.acquire);
        QCOMPARE(s.seen, 0);
    }
};
DOA_TEST(RecordingTests)
#include "test_recording.moc"
