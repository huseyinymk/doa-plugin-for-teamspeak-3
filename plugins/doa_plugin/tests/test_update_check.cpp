// DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
// Copyright (C) 2026 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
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

#include "fake_server.h"
#include "fake_web.h"

#include "core/general_settings.h"
#include "core/settings_store.h"
#include "logic/new_version.h"
#include "logic/project_link.h"
#include "modules/settings/update_check.h"
#include "plugin_info.h"
#include "ui/general_page.h"

#include <QCheckBox>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QtTest>

using namespace doa;

namespace {
// GitHub's answer about a release with this tag (moc of Qt 5 loses the class behind a raw string literal).
QByteArray release(const char* tag) { return QJsonDocument(QJsonObject{{"tag_name", tag}, {"name", "x"}}).toJson(); }

qint64 lookedAt() { return static_cast<qint64>(Plugin::instance().settings().global().value("updates").toObject().value("lookedAt").toDouble()); }
void setLookedAt(qint64 secs)
{
    QJsonObject g = Plugin::instance().settings().global();
    g["updates"] = QJsonObject{{"lookedAt", static_cast<double>(secs)}};
    Plugin::instance().settings().setGlobal(g);
}
qint64 now() { return QDateTime::currentSecsSinceEpoch(); }
}  // namespace

class UpdateCheckTests : public QObject {
    Q_OBJECT
  private slots:
    void readsTheNumberOfTheNewestRelease()
    {
        QCOMPARE(newestVersion(release("v1.2.3")), QString("1.2.3"));
        QCOMPARE(newestVersion(release("2.0")), QString("2.0"));
        for (const char* tag : {"", "v1", "v1.2.3-beta", "v1.2.3\n", "v1.2.3[url=http://x]", "v1.2.3<img src=x>", "v99999999999.0"})
            QVERIFY2(newestVersion(release(tag)).isEmpty(), tag);
        for (const char* answer : {"", "no json", "[]", "{}", "{\"tag_name\":5}"})
            QVERIFY2(newestVersion(answer).isEmpty(), answer);
    }

    void comparesNumberByNumber()
    {
        QVERIFY(isNewerVersion("1.0.1", "1.0.0"));
        QVERIFY(isNewerVersion("1.10.0", "1.9.9"));
        QVERIFY(isNewerVersion("2.0", "1.9.9"));
        QVERIFY(!isNewerVersion("1.0.0", "1.0.0"));
        QVERIFY(!isNewerVersion("1.0", "1.0.0"));
        QVERIFY(!isNewerVersion("1.0.0", "1.0"));
        QVERIFY(!isNewerVersion("0.9.9", "1.0.0"));
        QVERIFY(!isNewerVersion("", "1.0.0"));
    }

    void aNewerVersionIsSaidInTheChatWithItsLink()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeGitHub github(release("v99.0.0"));
        UpdateCheckModule m;
        m.look();
        QTRY_COMPARE(s.printed.size(), 1);
        QVERIFY2(s.printed.first().contains("99.0.0"), qPrintable(s.printed.first()));
        QVERIFY2(s.printed.first().contains("[url]https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest[/url]"), qPrintable(s.printed.first()));
        QVERIFY(qAbs(lookedAt() - now()) < 60);
        m.look();  // answered today: not asked again
        QTest::qWait(100);
        QCOMPARE(github.questions, 1);
    }

    void onlyTheNameAndTheVersionAreSent()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeGitHub github(release("v99.0.0"));
        UpdateCheckModule m;
        m.look();
        QTRY_COMPARE(github.questions, 1);
        // Accept-Language would tell the language of Windows: a fixed one is sent
        QCOMPARE(github.sent(), (QStringList{"GET /latest HTTP/1.1", "Accept", "Accept-Encoding", "Accept-Language", "Connection", "Host", "User-Agent"}));
        QVERIFY2(github.question.contains("User-Agent: DOA-Plugin/" PLUGIN_VERSION "\r\n"), github.question.constData());
        QVERIFY2(github.question.contains("Accept-Language: en\r\n"), github.question.constData());
    }

    void theNewestVersionSaysNothing()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeGitHub github(release("v" PLUGIN_VERSION));
        UpdateCheckModule m;
        m.look();
        QTRY_VERIFY(lookedAt() > 0);
        QVERIFY(s.printed.isEmpty());
    }

    void asksOnlyWhenItIsTimeAndSwitchedOn()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeGitHub github(release("v99.0.0"));
        UpdateCheckModule m;
        SettingsStore& store = Plugin::instance().settings();
        QVERIFY(GeneralSettings::load(store).updateCheck);  // on by default
        setLookedAt(now() - 23 * 3600);
        m.look();
        GeneralSettings g = GeneralSettings::load(store);
        g.updateCheck = false;
        g.save(store);
        setLookedAt(0);
        m.look();
        QTest::qWait(150);
        QCOMPARE(github.questions, 0);
        g.updateCheck = true;
        g.save(store);
        setLookedAt(now() + 5 * 24 * 3600);  // the clock was set back since
        m.look();
        QTRY_COMPARE(github.questions, 1);
    }

    void waitsForAChatThatIsConnected()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeGitHub github(release("v99.0.0"));
        UpdateCheckModule m;
        s.tabs[s.current].connected = false;
        m.look();  // its line would be printed where nobody sees it
        QTest::qWait(150);
        QCOMPARE(github.questions, 0);
        QCOMPARE(lookedAt(), qint64(0));
        s.tabs[s.current].connected = true;
        m.look();
        QTRY_COMPARE(s.printed.size(), 1);
    }

    void noAnswerIsTriedAgainTheNextTime()
    {
        FakeServer s;
        s.addTab(1, 1);
        UpdateCheckModule m;
        {
            FakeGitHub github("{}", "404 Not Found");
            m.look();
            QTRY_COMPARE(github.questions, 1);
            QTest::qWait(100);
        }
        {
            FakeGitHub github("a sign-in page of a hotel's network");
            m.look();
            QTRY_COMPARE(github.questions, 1);
            QTest::qWait(100);
        }
        QCOMPARE(lookedAt(), qint64(0));
        QVERIFY(s.printed.isEmpty());
    }

    void aHugeAnswerIsCutOff()
    {
        FakeGitHub github(QByteArray(3 * 1024 * 1024, ' ') + release("v99.0.0"));
        QObject owner;
        NewestVersion newest{"?", QString(), QString()};
        askNewestVersion(&owner, updatesLink().own, [&](const NewestVersion& n) { newest = n; });
        QTRY_COMPARE(newest.version, QString());
        QVERIFY(!newest.error.isEmpty());
    }

    void theOwnerCancelsTheQuestion()
    {
        FakeGitHub github(release("v99.0.0"));
        github.silent = true;
        auto* owner = new QObject;
        bool called = false;
        askNewestVersion(owner, updatesLink().own, [&](const NewestVersion&) { called = true; });
        QTRY_VERIFY(!github.question.isEmpty());
        delete owner;
        QTest::qWait(50);
        QVERIFY(!called);
    }

    void theGeneralPageSwitchesItAndAsksNow()
    {
        FakeServer s;
        s.addTab(1, 1);
        GeneralPage page;
        page.load();
        auto* daily = page.findChild<QCheckBox*>("updateCheck");
        auto* button = page.findChild<QPushButton*>("checkNow");
        auto* answer = page.findChild<QLabel*>("updateAnswer");
        QVERIFY(daily && button && answer);
        QVERIFY(daily->isChecked());
        QVERIFY(answer->text().isEmpty());
        QVERIFY(answer->openExternalLinks());
        daily->setChecked(false);
        page.apply();
        QVERIFY(!GeneralSettings::load(Plugin::instance().settings()).updateCheck);
        {
            FakeGitHub github(release("v99.0.0"));
            button->click();  // asked for: also while it is switched off
            QVERIFY(!button->isEnabled());
            QTRY_VERIFY(button->isEnabled());
            QVERIFY2(answer->text().contains("99.0.0"), qPrintable(answer->text()));
            QVERIFY2(answer->text().contains("href=\"https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest\""), qPrintable(answer->text()));
        }
        {
            FakeGitHub github(release("v" PLUGIN_VERSION));
            button->click();
            QTRY_VERIFY(button->isEnabled());
            QVERIFY2(answer->text().contains(PLUGIN_VERSION) && !answer->text().contains("href"), qPrintable(answer->text()));
        }
        {
            FakeGitHub github("<b>x</b>", "500 <b>Oops</b>");
            button->click();
            QTRY_VERIFY(button->isEnabled());
            QVERIFY2(!answer->text().contains("<b>"), qPrintable(answer->text()));  // an answer is never read as HTML
            QVERIFY(!answer->text().contains("99.0.0"));
        }
        QVERIFY(s.printed.isEmpty());
    }
};
DOA_TEST(UpdateCheckTests)

#include "test_update_check.moc"
