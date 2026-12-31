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

#include "logic/protection/follow_logic.h"

#include <QtTest>

using namespace doa;

namespace {
constexpr anyID kMe = 1, kTarget = 7, kOther = 9;
ClientMoveEvent ev(ClientMoveEvent::Kind kind, anyID client, uint64 from, uint64 to, anyID mover = 0)
{
    ClientMoveEvent e;
    e.kind = kind;
    e.sch = 1;
    e.clientId = client;
    e.oldChannel = from;
    e.newChannel = to;
    e.moverId = mover;
    return e;
}
}  // namespace

class FollowTests : public QObject {
    Q_OBJECT
  private slots:
    void targetChangesChannelMovesMe()
    {
        FollowState s{kTarget, {}};
        const FollowStep st = followStep(s, ev(ClientMoveEvent::Move, kTarget, 1, 8), kMe, 1, false);
        QCOMPARE(st.kind, FollowStep::MoveMe);
        QCOMPARE(st.channel, uint64(8));
    }

    void aNewConnectionIsNotTheTarget()
    {
        // they left unseen (in a channel I am not subscribed to) and the server gave their id to somebody else
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kTarget, 0, 8), kMe, 1, false).kind, FollowStep::Stop);
    }

    void targetMovedByOthersAlsoFollowed()
    {
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Moved, kTarget, 1, 9, kOther), kMe, 1, false).kind, FollowStep::MoveMe);
    }

    void targetIntoMyChannelNothingToDo()
    {
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kTarget, 8, 1), kMe, 1, false).kind, FollowStep::Nothing);
    }

    void myFollowMoveIsNotLeaving()
    {
        FollowState s{kTarget, {8}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kMe, 1, 8), kMe, 8, false).kind, FollowStep::Nothing);
        QVERIFY(s.heading.isEmpty());
    }

    void targetBouncesBackIFollowBack()
    {
        // I am in 1 with the target; someone moves the target to 8 and their Anti Move puts them back before my
        // follow move lands: I end up with them in 1, still following
        FollowState s{kTarget, {}};
        FollowStep st = followStep(s, ev(ClientMoveEvent::Moved, kTarget, 1, 8, kOther), kMe, 1, false);
        QCOMPARE(st.kind, FollowStep::MoveMe);
        s.heading << st.channel;  // the module's move request
        st = followStep(s, ev(ClientMoveEvent::Move, kTarget, 8, 1), kMe, 1, false);
        QCOMPARE(st.kind, FollowStep::MoveMe);
        QCOMPARE(st.channel, uint64(1));
        s.heading << st.channel;
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kMe, 1, 8, kMe), kMe, 8, false).kind, FollowStep::Nothing);
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kMe, 8, 1, kMe), kMe, 1, false).kind, FollowStep::Nothing);
        QVERIFY(s.heading.isEmpty());
    }

    void targetHopsTwiceBeforeIArrive()
    {
        FollowState s{kTarget, {}};
        FollowStep st = followStep(s, ev(ClientMoveEvent::Move, kTarget, 1, 8), kMe, 1, false);
        s.heading << st.channel;
        st = followStep(s, ev(ClientMoveEvent::Move, kTarget, 8, 9), kMe, 1, false);
        QCOMPARE(st.kind, FollowStep::MoveMe);
        QCOMPARE(st.channel, uint64(9));
        s.heading << st.channel;
        // my first follow move lands in 8: not "I changed channel"
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kMe, 1, 8, kMe), kMe, 8, false).kind, FollowStep::Nothing);
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kMe, 8, 9, kMe), kMe, 9, false).kind, FollowStep::Nothing);
        QVERIFY(s.heading.isEmpty());
    }

    void iMoveMyselfStops()
    {
        FollowState s{kTarget, {}};
        const FollowStep st = followStep(s, ev(ClientMoveEvent::Move, kMe, 8, 3), kMe, 3, false);
        QCOMPARE(st.kind, FollowStep::Stop);
        QCOMPARE(st.reason, QStringLiteral("you changed channel"));
    }

    void someoneElseMovesMeStops()
    {
        FollowState s{kTarget, {}};
        const FollowStep st = followStep(s, ev(ClientMoveEvent::Moved, kMe, 8, 3, kOther), kMe, 3, false);
        QCOMPARE(st.kind, FollowStep::Stop);
        QCOMPARE(st.reason, QStringLiteral("you were moved"));
    }

    void channelKickStops()
    {
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::KickChannel, kMe, 8, 1, kOther), kMe, 1, false).kind, FollowStep::Stop);
    }

    void targetLeavesServerStops()
    {
        for (auto kind : {ClientMoveEvent::Move, ClientMoveEvent::Timeout, ClientMoveEvent::KickServer}) {
            FollowState s{kTarget, {}};
            const FollowStep st = followStep(s, ev(kind, kTarget, 8, 0), kMe, 8, false);
            QCOMPARE(st.kind, FollowStep::Stop);
            QCOMPARE(st.reason, QStringLiteral("they left the server"));
        }
    }

    void targetHiddenBySubscriptionKeepsFollowing()
    {
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Subscription, kTarget, 8, 0), kMe, 1, false).kind, FollowStep::Nothing);
    }

    void otherClientsIgnored()
    {
        FollowState s{kTarget, {}};
        QCOMPARE(followStep(s, ev(ClientMoveEvent::Move, kOther, 1, 8), kMe, 1, false).kind, FollowStep::Nothing);
    }
};
DOA_TEST(FollowTests)
#include "test_follow.moc"
