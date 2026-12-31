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

#include "core/plugin.h"
#include "ui/protection_widgets.h"

#include <QComboBox>
#include <QLineEdit>
#include <QTextDocument>
#include <QtTest>
#include <cstdlib>
#include <cstring>

using namespace doa;

namespace {
// A server with two channels: 1 "Lobby" (default) and 2 "Room".
unsigned fakeChannelList(uint64, uint64** out)
{
    auto* ids = static_cast<uint64*>(std::malloc(3 * sizeof(uint64)));
    ids[0] = 1;
    ids[1] = 2;
    ids[2] = 0;
    *out = ids;
    return ERROR_ok;
}
unsigned fakeChannelString(uint64, uint64 cid, size_t flag, char** out)
{
    if (flag != CHANNEL_NAME)
        return ERROR_not_implemented;
    const char* name = cid == 1 ? "Lobby" : "Room";
    *out = static_cast<char*>(std::malloc(std::strlen(name) + 1));
    std::memcpy(*out, name, std::strlen(name) + 1);
    return ERROR_ok;
}
unsigned fakeChannelInt(uint64, uint64 cid, size_t flag, int* out)
{
    *out = flag == CHANNEL_FLAG_DEFAULT && cid == 1 ? 1 : 0;
    return ERROR_ok;
}
unsigned fakeChannelU64(uint64, uint64 cid, size_t flag, uint64* out)
{
    *out = flag == CHANNEL_ORDER && cid == 2 ? 1 : 0;  // Room below Lobby
    return ERROR_ok;
}
unsigned fakeParent(uint64, uint64, uint64* out)
{
    *out = 0;
    return ERROR_ok;
}
unsigned fakeFree(void* p)
{
    std::free(p);
    return ERROR_ok;
}

struct FakeServer {
    FakeServer()
    {
        TS3Functions f{};
        f.getChannelList = fakeChannelList;
        f.getChannelVariableAsString = fakeChannelString;
        f.getChannelVariableAsInt = fakeChannelInt;
        f.getChannelVariableAsUInt64 = fakeChannelU64;
        f.getParentChannelOfChannel = fakeParent;
        f.freeMemory = fakeFree;
        Plugin::instance().setFunctions(f);
    }
    ~FakeServer() { Plugin::instance().setFunctions(TS3Functions{}); }
};

GuardRule ruleWith(GuardAction a, uint64 target)
{
    GuardRule r;
    r.action = a;
    r.targetChannel = target;
    return r;
}
}  // namespace

class RuleWidgetTests : public QObject {
    Q_OBJECT
  private slots:
    void aLongMessageSurvivesALookAtPoke()
    {
        NotifyActionWidget w("Tell them", "%1");
        const QString text(300, 'x');
        w.setAction({true, NotifyAction::Message, text});
        auto* kind = w.findChild<QComboBox*>("notifyKind");
        kind->setCurrentIndex(0);
        QCOMPARE(w.action().text.size(), 100);
        kind->setCurrentIndex(1);
        QCOMPARE(w.action().text, text);
        kind->setCurrentIndex(0);
        w.findChild<QLineEdit*>("notifyText")->setText("short");  // written anew: that is the text now
        kind->setCurrentIndex(1);
        QCOMPARE(w.action().text, QString("short"));
    }

    void untouchedRuleKeepsNoTarget()
    {
        // a channel merely clicked in Anti Channel Join must not differ from the default rule (else it is saved)
        FakeServer fake;
        GuardRuleWidget w(true);
        w.setRule(7, GuardRule{});
        QCOMPARE(w.rule().targetChannel, uint64(0));
        QCOMPARE(w.rule().toJson(), GuardRule{}.toJson());
    }

    void deletedTargetIsKeptAndShown()
    {
        // a Move-to rule whose target channel was deleted is not silently moved to the first channel
        FakeServer fake;
        GuardRuleWidget w(true);
        w.setRule(7, ruleWith(GuardAction::MoveTo, 99));
        QCOMPARE(w.rule().targetChannel, uint64(99));
        auto* combo = w.findChild<QComboBox*>("guardTarget");
        QVERIFY(combo);
        QVERIFY(combo->currentText().contains("99"));
    }

    void existingTargetIsSelected()
    {
        FakeServer fake;
        GuardRuleWidget w(true);
        w.setRule(7, ruleWith(GuardAction::MoveTo, 2));
        QCOMPARE(w.rule().targetChannel, uint64(2));
        auto* combo = w.findChild<QComboBox*>("guardTarget");
        combo->setCurrentIndex(combo->findData(qulonglong(1)));
        QCOMPARE(w.rule().targetChannel, uint64(1));
    }

    void newerVersionsActionSurvivesAnUntouchedSave()
    {
        FakeServer fake;
        const GuardRule stored = GuardRule::fromJson({{"action", "banForAnHour"}});
        GuardRuleWidget w(true);
        auto* action = w.findChild<QComboBox*>("guardAction");
        QVERIFY(action);
        w.setRule(7, stored);
        QCOMPARE(action->currentText(), guardActionName(GuardAction::WarnOnly));
        QVERIFY(action->toolTip().contains("banForAnHour"));
        QCOMPARE(w.rule().toJson().value("action").toString(), QString("banForAnHour"));  // another field was edited
        // "Warn only" chosen by the user is the action from now on
        emit action->activated(action->currentIndex());
        QCOMPARE(w.rule().toJson().value("action").toString(), QString("warnOnly"));
        QVERIFY(action->toolTip().isEmpty());
        // so is any other one
        w.setRule(7, stored);
        action->setCurrentIndex(action->findData(int(GuardAction::KickChannel)));
        QCOMPARE(w.rule().toJson().value("action").toString(), QString("kickChannel"));
        QVERIFY(w.rule().unknownAction.isEmpty());
    }

    void toolTipsShowOtherPeoplesTextAsItIs()
    {
        // a blocked message or a channel name with a tag would be rendered (and an image in it loaded)
        const QString evil = "<img src=\"//example/x.png\"> & more";
        const QString tip = plainToolTip(evil);
        QVERIFY(!tip.contains("<img"));
        QTextDocument doc;
        doc.setHtml(tip);
        QCOMPARE(doc.toPlainText(), evil);
        QCOMPARE(plainToolTip("Tom & Jerry"), QString("Tom & Jerry"));  // no markup: unchanged
    }

    void otherActionsKeepTheStoredTarget()
    {
        FakeServer fake;
        GuardRuleWidget w(true);
        w.setRule(7, ruleWith(GuardAction::KickChannel, 2));
        QCOMPARE(w.rule().targetChannel, uint64(2));
        GuardRuleWidget stay(false);  // Stay Away has no target channel at all
        stay.setRule(7, ruleWith(GuardAction::MoveBack, 0));
        QCOMPARE(stay.rule().targetChannel, uint64(0));
    }
};
DOA_TEST(RuleWidgetTests)

#include "test_rule_widget.moc"
