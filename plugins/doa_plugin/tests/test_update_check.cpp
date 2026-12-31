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

#include "fake_server.h"
#include "fake_web.h"

#include "core/general_settings.h"
#include "core/settings_store.h"
#include "logic/new_version.h"
#include "logic/project_link.h"
#include "modules/settings/update_check.h"
#include "plugin_info.h"
#include "ui/general_page.h"

#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QtTest>

using namespace doa;

namespace {
// GitHub's answer about a release with this tag (moc of Qt 5 loses the class behind a raw string literal).
QByteArray release(const char* tag) { return QJsonDocument(QJsonObject{{"tag_name", tag}, {"name", "x"}}).toJson(); }

QByteArray releaseWith(const QJsonObject& change, const QString& notes = QString()) { return releaseAnswer("99.0.0", "the new plugin", notes, change); }
const QString kSha = QCryptographicHash::hash("the new plugin", QCryptographicHash::Sha256).toHex();

qint64 lookedAt() { return static_cast<qint64>(Plugin::instance().settings().global().value("updates").toObject().value("lookedAt").toDouble()); }
void setLookedAt(qint64 secs)
{
    QJsonObject g = Plugin::instance().settings().global();
    g["updates"] = QJsonObject{{"lookedAt", static_cast<double>(secs)}};
    Plugin::instance().settings().setGlobal(g);
}
QWidget* updateWindow()
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == "doa_update" && w->isVisible())
            return w;
    return nullptr;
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

    void readsThePackageOfTheRelease()
    {
        const ReleasePackage p = releasePackage(updatesLink().own, releaseWith({}));
        QCOMPARE(p.address, QString("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/download/v99.0.0/doa_plugin-99.0.0.ts3_plugin"));
        QCOMPARE(p.size, qint64(14));
        QCOMPARE(p.sha256, kSha.toLatin1());
        // the repository was moved and the user confirmed it: its packages are taken, and only those
        const QString moved = "https://api.github.com/repos/New/name/releases/latest";
        QVERIFY(releasePackage(moved, releaseWith({})).address.isEmpty());
        QVERIFY(!releasePackage(moved, releaseWith({{"browser_download_url", "https://github.com/new/name/releases/download/v99.0.0/doa_plugin-99.0.0.ts3_plugin"}})).address.isEmpty());
    }

    void aPackageThatCannotBeCheckedIsNotTaken()
    {
        const QString file = "/doa_plugin-99.0.0.ts3_plugin", repository = "https://github.com/huseyinymk/doa-plugin-for-teamspeak-3";
        const QList<QJsonObject> wrong{
            {{"digest", QJsonValue()}},
            {{"digest", "sha256:12"}},
            {{"digest", QStringLiteral("md5:") + kSha}},
            {{"size", 0}},
            {{"size", 65 * 1024 * 1024}},
            {{"name", "doa_plugin-98.0.0.ts3_plugin"}},
            {{"browser_download_url", "https://example.org/huseyinymk/doa-plugin-for-teamspeak-3/releases/download/v99.0.0" + file}},
            {{"browser_download_url", "http" + repository.mid(5) + "/releases/download/v99.0.0" + file}},
            {{"browser_download_url", repository + "-x/releases/download/v99.0.0" + file}},
            {{"browser_download_url", repository + "/releases/download/v1.0.0" + file}},
            {{"browser_download_url", repository + "/releases/download/v99.0.0/../../../../../x/y" + file}}};
        for (const QJsonObject& change : wrong)
            QVERIFY2(releasePackage(updatesLink().own, releaseWith(change)).address.isEmpty(), QJsonDocument(change).toJson().constData());
        QVERIFY(!releasePackage(updatesLink().own, releaseWith({})).address.isEmpty());
        QVERIFY(releasePackage(updatesLink().own, release("v99.0.0")).address.isEmpty());
        QVERIFY(releasePackage(updatesLink().own, "no json").address.isEmpty());
        QVERIFY(releasePackage("https://example.org/latest", releaseWith({})).address.isEmpty());  // not GitHub: only the page is offered
    }

    void readsWhatIsNew()
    {
        QCOMPARE(releaseNotes(releaseWith({}, "### Added\r\n\r\n- One\r\n- Two\r\n\r\n## Install\r\n\r\nDownload it below.\r\n")), QString("### Added\n\n- One\n- Two"));
        QCOMPARE(releaseNotes(releaseWith({}, "Look: ![a picture](file://server/x.png)")), QString("Look: [a picture](file://server/x.png)"));  // nothing is loaded to show it
        QCOMPARE(releaseNotes(releaseWith({}, QString(50000, 'x'))).size(), 20000);
        QCOMPARE(releaseNotes("no json"), QString());
    }

    void aNewerVersionIsShown()
    {
        FakeServer s;  // (its tab is not connected: nobody has to be on a server for it)
        FakeRelease github("99.0.0");
        UpdateCheckModule m;
        m.look();
        QTRY_VERIFY(updateWindow());
        QVERIFY2(updateWindow()->findChild<QLabel*>("title")->text().contains("99.0.0"), qPrintable(updateWindow()->findChild<QLabel*>("title")->text()));
        QCOMPARE(updateWindow()->findChild<QTextBrowser*>("notes")->toPlainText(), QString("Added\nSomething new"));
        QVERIFY(qAbs(lookedAt() - now()) < 60);
        m.look();  // answered today: not asked again
        QTest::qWait(100);
        QCOMPARE(github.questions, 1);
    }

    void aSkippedVersionIsNotShownAgainButTheNextOneIs()
    {
        FakeServer s;
        UpdateCheckModule m;
        const auto lookTomorrow = [&](const QString& version) {
            FakeRelease github(version);
            rememberAboutUpdates("lookedAt", static_cast<double>(now() - 25 * 3600));
            m.look();
            QTRY_COMPARE(github.questions, 1);
            QTRY_VERIFY(lookedAt() > now() - 60);
            QTest::qWait(50);
        };
        lookTomorrow("99.0.0");
        QVERIFY(updateWindow());
        updateWindow()->findChild<QPushButton*>("later")->click();
        QTRY_VERIFY(!updateWindow());
        lookTomorrow("99.0.0");  // later = tomorrow
        QVERIFY(updateWindow());
        updateWindow()->findChild<QPushButton*>("skip")->click();
        QTRY_VERIFY(!updateWindow());
        lookTomorrow("99.0.0");
        QVERIFY(!updateWindow());
        lookTomorrow("99.0.1");
        QVERIFY(updateWindow());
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
        QTest::qWait(50);
        QVERIFY(!updateWindow());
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
        QVERIFY(!updateWindow());
    }

    void aHugeAnswerIsCutOff()
    {
        FakeGitHub github(QByteArray(3 * 1024 * 1024, ' ') + release("v99.0.0"));
        QObject owner;
        NewestVersion newest;
        newest.version = "?";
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
        daily->setChecked(false);
        page.apply();
        QVERIFY(!GeneralSettings::load(Plugin::instance().settings()).updateCheck);
        {
            FakeRelease github("99.0.0");
            rememberAboutUpdates("skipped", "99.0.0");
            button->click();  // asked for: also while it is switched off, and a skipped one
            QVERIFY(!button->isEnabled());
            QTRY_VERIFY(button->isEnabled());
            QVERIFY2(answer->text().contains("99.0.0"), qPrintable(answer->text()));
            QVERIFY(updateWindow());
            updateWindow()->close();
            QTRY_VERIFY(!updateWindow());
        }
        {
            FakeGitHub github(release("v" PLUGIN_VERSION));
            button->click();
            QTRY_VERIFY(button->isEnabled());
            QVERIFY2(answer->text().contains(PLUGIN_VERSION), qPrintable(answer->text()));
            QVERIFY(!updateWindow());
        }
        {
            FakeGitHub github("<b>x</b>", "500 <b>Oops</b>");
            button->click();
            QTRY_VERIFY(button->isEnabled());
            QCOMPARE(answer->textFormat(), Qt::PlainText);  // an answer is never read as HTML
            QVERIFY(!answer->text().contains("99.0.0"));
        }
    }

    void cleanup() { closeDoaWindows(); }
};
DOA_TEST(UpdateCheckTests)

#include "test_update_check.moc"
