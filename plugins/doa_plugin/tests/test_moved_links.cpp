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

#include "core/settings_store.h"
#include "logic/project_link.h"
#include "modules/settings/moved_links.h"
#include "modules/settings/update_check.h"
#include "ui/general_page.h"

#include <QAbstractEventDispatcher>
#include <QApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QLabel>
#include <QLayout>
#include <QPushButton>
#include <QtTest>

using namespace doa;

namespace {
const char* const kMoved = "https://codeberg.org/someone/doa-plugin";

QByteArray release(const char* tag, const char* page = "") { return QJsonDocument(QJsonObject{{"tag_name", tag}, {"html_url", page}}).toJson(); }

QDialog* box(const char* name = "doa_link_moved")
{
    for (QWidget* w : QApplication::topLevelWidgets())
        if (w->objectName() == QLatin1String(name) && w->isVisible())
            return static_cast<QDialog*>(w);
    return nullptr;
}
QString text(QWidget* window, const char* label)
{
    QString t = window->findChild<QLabel*>(label)->text().remove(QChar(0x200B));
    return t.remove(QRegularExpression("<[^>]*>"));
}
void press(QWidget* window, const char* button) { window->findChild<QPushButton*>(button)->click(); }

// What the browser would open.
struct Browser : QObject {
    Q_OBJECT
  public:
    Browser() { QDesktopServices::setUrlHandler("https", this, "open"); }
    ~Browser() override { QDesktopServices::unsetUrlHandler("https"); }
    QStringList opened;
  public slots:
    void open(const QUrl& url) { opened << url.toString(); }
};

// The answer of findLink().
struct Found {
    QString address;
    bool refused = false;
    int answers = 0;
    void look(QWidget* parent, const ProjectLink& link, LinkAsked by)
    {
        findLink(parent, parent, link, by, [this](const QString& a, bool r) { address = a, refused = r, ++answers; });
    }
};
}  // namespace

class MovedLinksTests : public QObject {
    Q_OBJECT
  private slots:
    // Installed copies ask for these names for ever, and the developer's server has exactly these.
    void theNamesOnTheServerStay()
    {
        QCOMPARE(sourceCodeLink().name, QString("doa-plugin-source-code"));
        QCOMPARE(sourceCodeLink().own, QString("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3"));
        QCOMPARE(profileLink().name, QString("github"));
        QCOMPARE(profileLink().own, QString("https://github.com/huseyinymk"));
        QCOMPARE(updatesLink().name, QString("doa-plugin-updates"));
        QCOMPARE(updatesLink().own, QString("https://api.github.com/repos/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"));
        QCOMPARE(linkServer(), QString("https://yamakoglu.com/r/"));
        QCOMPARE(developerSite(), QString("https://yamakoglu.com/my-projects"));
    }

    // PRIVACY.md says whom the plugin asks and how to stop it, and every README leads there.
    void thePrivacyPageNamesWhoIsAsked()
    {
        const QDir repo(QStringLiteral(DOA_REPOSITORY));
        const auto read = [](const QString& path) {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
        };
        const QString page = read(repo.filePath("PRIVACY.md"));
        QVERIFY(page.contains("**" + QUrl(linkServer()).host() + "**"));
        QCOMPARE(QUrl(updatesLink().own).host(), QString("api.github.com"));
        QVERIFY(page.contains("**GitHub:**"));
        QVERIFY(page.contains("**Look for a new version once a day**"));
        QVERIFY(read(repo.filePath("README.md")).contains("](PRIVACY.md)"));
        const QDir translated(repo.filePath("docs/i18n"));
        const QStringList readmes = translated.entryList({"README.*.md"});
        QCOMPARE(readmes.size(), 28);
        for (const QString& name : readmes)
            QVERIFY2(read(translated.filePath(name)).contains("](../../PRIVACY.md)"), qPrintable(name));
    }

    void onlyPlainEncryptedAddressesAreAccepted()
    {
        for (const QString& good : {QString(kMoved), sourceCodeLink().own, updatesLink().own, QString("https://example.org"), QString("https://example.org:8443/a?b=c&d=%20#e"),
                                    "https://example.org/" + QString(280, 'a')})
            QCOMPARE(acceptedAddress(good), good);
        for (const QString& bad : {QString(), QString("http://example.org/"), QString("ftp://example.org/"), QString("file:///C:/Windows/explorer.exe"), QString("javascript:alert(1)"),
                                   QString("//example.org/"), QString("/doa-plugin"), QString("https://"), QString("https:///x"), QString("https://github.com@example.org/"),
                                   QString("https://github.com:80@example.org/"), QString("https://example.org\\@github.com/"), QString("https://example.org/a b"),
                                   QString("https://example.org/\n"), QString("https://example.org/\"onclick="), QString("https://example.org/<b>"), QString("https://example.org/[url]"),
                                   QString::fromUtf8("https://gith\xD1\x83" "b.com/"), QString::fromUtf8("https://example.org/\xE2\x80\xAE" "gpj"), "https://example.org/" + QString(281, 'a')})
            QVERIFY2(acceptedAddress(bad).isEmpty(), qPrintable(bad));
    }

    void aSlashOrACapitalIsNoOtherAddress()
    {
        QVERIFY(sameAddress("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/", "https://GitHub.com/HuseyinYmk/doa-plugin-for-teamspeak-3"));
        QVERIFY(!sameAddress("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3", "https://github.com/huseyinymk/doa-plugin-for-teamspeak-32"));
    }

    void theDownloadPageFollowsTheAddressThatWasAsked()
    {
        QCOMPARE(downloadPage(updatesLink().own, release("v2.0.0", "https://evil.example/")), QString("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"));
        QCOMPARE(downloadPage("https://api.github.com/repos/new/name/releases/latest", {}), QString("https://github.com/new/name/releases/latest"));
        const QString other = "https://codeberg.org/api/v1/repos/someone/doa-plugin/releases/latest";
        QCOMPARE(downloadPage(other, release("v2.0.0", "https://codeberg.org/someone/doa-plugin/releases/tag/v2.0.0")), QString("https://codeberg.org/someone/doa-plugin/releases/tag/v2.0.0"));
        QCOMPARE(downloadPage(other, release("v2.0.0", "https://evil.example/")), developerSite());
        QCOMPARE(downloadPage(other, "no json"), developerSite());
    }

    void theExpectedAddressOpensWithoutAWord()
    {
        FakeServer s;
        Browser browser;
        QWidget window;
        FakeLinks links(sourceCodeLink(), "https://github.com/HuseyinYmk/doa-plugin-for-teamspeak-3/");
        bool finished = false;
        openLink(&window, sourceCodeLink(), [&] { finished = true; });
        QTRY_VERIFY(finished);
        QVERIFY(!box());
        QCOMPARE(browser.opened, QStringList(sourceCodeLink().own));  // the known one, not what was sent
        // a fixed language, only name and version: nothing tells who asks
        QCOMPARE(links.sent(), (QStringList{"GET /r/doa-plugin-source-code HTTP/1.1", "Accept-Encoding", "Accept-Language", "Connection", "Host", "User-Agent"}));
        QVERIFY2(links.question.contains("User-Agent: DOA-Plugin/") && links.question.contains("Accept-Language: en\r\n"), links.question.constData());
        QVERIFY(!Plugin::instance().settings().global().contains("links"));
    }

    void withoutAUsableAnswerTheKnownAddressOpens()
    {
        FakeServer s;
        QWidget window;
        const auto opens = [&window] {
            Browser browser;
            bool finished = false;
            openLink(&window, sourceCodeLink(), [&] { finished = true; });
            return QTest::qWaitFor([&] { return finished; }, 5000) && !box() ? browser.opened : QStringList("nothing");
        };
        const QStringList own(sourceCodeLink().own);
        QCOMPARE(opens(), own);  // nobody there
        {
            FakeLinks links;  // 404
            QCOMPARE(opens(), own);
        }
        for (const char* address : {"http://example.org/", "javascript:alert(1)", "https://github.com@example.org/", "/doa-plugin", "https://example.org/<b>"}) {
            FakeLinks links(sourceCodeLink(), address);
            QCOMPARE(opens(), own);
            QCOMPARE(links.questions, 1);  // it was not followed either
        }
        FakeLinks links(sourceCodeLink(), kMoved);
        links.status = "200 OK";  // no redirect: the header means nothing
        QCOMPARE(opens(), own);
    }

    void threeSecondsAreEnough()
    {
        FakeServer s;
        Browser browser;
        QWidget window;
        FakeLinks links(sourceCodeLink(), kMoved);
        links.silent = true;
        QElapsedTimer clock;
        clock.start();
        openLink(&window, sourceCodeLink());
        QTRY_COMPARE_WITH_TIMEOUT(browser.opened, QStringList(sourceCodeLink().own), 6000);
        QVERIFY2(clock.elapsed() >= 2800 && clock.elapsed() < 4500, qPrintable(QString::number(clock.elapsed())));
    }

    void aNewAddressOpensOnlyAfterItWasConfirmed()
    {
        FakeServer s;
        Browser browser;
        QWidget window;
        FakeLinks links(sourceCodeLink(), kMoved);
        openLink(&window, sourceCodeLink());
        QTRY_VERIFY(box());
        QCOMPARE(text(box(), "expected"), sourceCodeLink().own);
        QCOMPARE(text(box(), "offered"), QString(kMoved));
        QVERIFY(box()->findChild<QLabel*>("expected")->openExternalLinks());
        QVERIFY(!box()->findChild<QLabel*>("offered")->text().contains("href"));  // not from here
        QVERIFY(box()->findChild<QPushButton*>("cancel")->isDefault());
        QVERIFY(browser.opened.isEmpty());
        press(box(), "cancel");
        QTRY_VERIFY(!box());
        QVERIFY(browser.opened.isEmpty());

        openLink(&window, sourceCodeLink());  // a click asks again
        QTRY_VERIFY(box());
        press(box(), "confirm");
        QCOMPARE(browser.opened, QStringList(kMoved));
        QTRY_VERIFY(!box());

        openLink(&window, sourceCodeLink());  // remembered
        QTRY_COMPARE(browser.opened, (QStringList{kMoved, kMoved}));
        QVERIFY(!box());
        links.silent = true;  // also without an answer
        QCOMPARE(knownAddress(sourceCodeLink()), QString(kMoved));
        links.silent = false;

        links.addresses["/r/doa-plugin-source-code"] = "https://example.org/third";
        openLink(&window, sourceCodeLink());  // it moved again
        QTRY_VERIFY(box());
        QCOMPARE(text(box(), "expected"), QString(kMoved));
        box()->close();
        QTRY_VERIFY(!box());
        QCOMPARE(browser.opened.size(), 2);

        links.addresses["/r/doa-plugin-source-code"] = sourceCodeLink().own.toLatin1();
        openLink(&window, sourceCodeLink());  // back where it was: no question, and the other one is forgotten
        QTRY_COMPARE(browser.opened.size(), 3);
        QCOMPARE(browser.opened.last(), sourceCodeLink().own);
        QCOMPARE(knownAddress(sourceCodeLink()), sourceCodeLink().own);
    }

    void aNewVersionOfThePluginStartsWithItsOwnAddress()
    {
        FakeServer s;
        QWidget window;
        FakeLinks links(sourceCodeLink(), kMoved);
        Found found;
        found.look(&window, sourceCodeLink(), LinkAsked::ByUser);
        QTRY_VERIFY(box());
        press(box(), "confirm");
        QCOMPARE(knownAddress(sourceCodeLink()), QString(kMoved));
        QCOMPARE(knownAddress({sourceCodeLink().name, "https://example.org/newer"}), QString("https://example.org/newer"));
    }

    void whatWasWrittenIntoTheSettingsByHandIsCheckedToo()
    {
        FakeServer s;
        QJsonObject g = Plugin::instance().settings().global();
        g["links"] = QJsonObject{{sourceCodeLink().name, QJsonObject{{"own", sourceCodeLink().own}, {"confirmed", "file:///C:/Windows/explorer.exe"}}}};
        Plugin::instance().settings().setGlobal(g);
        QCOMPARE(knownAddress(sourceCodeLink()), sourceCodeLink().own);
    }

    void theDailyLookAsksOnceAboutEachNewAddress()
    {
        FakeServer s;
        QWidget window;
        FakeLinks links(updatesLink(), "https://api.github.com/repos/new/name/releases/latest");
        Found found;
        found.look(&window, updatesLink(), LinkAsked::ByTimer);
        QTRY_VERIFY(box());
        QCOMPARE(text(box(), "expected"), QString("https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"));  // pages people can open
        QCOMPARE(text(box(), "offered"), QString("https://github.com/new/name/releases/latest"));
        press(box(), "cancel");
        QCOMPARE(found.answers, 1);
        QVERIFY(found.refused);
        QCOMPARE(found.address, updatesLink().own);
        QTRY_VERIFY(!box());
        found.look(&window, updatesLink(), LinkAsked::ByTimer);
        QTRY_COMPARE(found.answers, 2);
        QVERIFY(!box());
        QCOMPARE(found.address, updatesLink().own);
        found.look(&window, updatesLink(), LinkAsked::ByUser);  // asked for: every time
        QTRY_VERIFY(box());
        press(box(), "confirm");
        QCOMPARE(found.address, QString("https://api.github.com/repos/new/name/releases/latest"));
        QTRY_VERIFY(!box());
        links.addresses["/r/doa-plugin-updates"] = "https://api.github.com/repos/newer/name/releases/latest";
        found.look(&window, updatesLink(), LinkAsked::ByTimer);
        QTRY_VERIFY(box());
        press(box(), "cancel");
    }

    void theVersionCheckAsksWhereToLookFirst()
    {
        FakeServer s;
        s.addTab(1, 1);
        FakeLinks links(updatesLink(), "https://api.github.com/repos/new/name/releases/latest");
        FakeGitHub github(release("v99.0.0"));
        UpdateCheckModule m;
        m.look();
        QTRY_VERIFY(box());
        QCOMPARE(github.questions, 0);  // nothing goes to GitHub before that
        m.look();  // an hour later, the question still open
        QTest::qWait(100);
        QCOMPARE(links.questions, 1);
        press(box(), "confirm");
        QTRY_VERIFY(box("doa_update"));
        QCOMPARE(github.questions, 1);
        Browser browser;
        press(box("doa_update"), "install");  // (this release has no package: the page is opened)
        QCOMPARE(browser.opened, QStringList("https://github.com/new/name/releases/latest"));
    }

    // A timer of QTimer::singleShot() belongs to Qt's event dispatcher. It outlives the plugin, and TeamSpeak crashed on it at its
    // exit: after a question about a link in 1.0.0, and after an update.
    void noTimerOutlivesThePlugin()
    {
        const auto left = [] {
            int n = 0;
            for (const QObject* o : QAbstractEventDispatcher::instance()->children())
                n += qstrcmp(o->metaObject()->className(), "QSingleShotTimer") == 0;
            return n;
        };
        const int before = left();
        FakeLinks links;
        links.silent = true;
        auto* owner = new QObject;
        askLinkServer(owner, sourceCodeLink(), [](const QString&) {});
        delete owner;
        QCOMPARE(left(), before);
        // and nowhere else in the plugin
        QDirIterator sources(QStringLiteral(DOA_REPOSITORY "/plugins/doa_plugin/src"), {"*.cpp", "*.h"}, QDir::Files, QDirIterator::Subdirectories);
        int files = 0;
        while (sources.hasNext()) {
            QFile f(sources.next());
            QVERIFY(f.open(QIODevice::ReadOnly));
            QVERIFY2(!f.readAll().contains("singleShot("), qPrintable(f.fileName()));
            ++files;
        }
        QVERIFY(files > 100);
    }

    void closingTheOwnerCancelsTheQuestion()
    {
        FakeServer s;
        Browser browser;
        FakeLinks links(sourceCodeLink(), kMoved);
        links.silent = true;
        auto* window = new QWidget;
        bool finished = false;
        openLink(window, sourceCodeLink(), [&] { finished = true; });
        QTRY_VERIFY(!links.question.isEmpty());
        delete window;
        QTest::qWait(3300);
        QVERIFY(!finished && browser.opened.isEmpty() && !box());
    }

    void moreInfoTellsWhyInTheDevelopersName()
    {
        FakeServer s;
        QWidget window;
        FakeLinks links(sourceCodeLink(), kMoved);
        Found found;
        found.look(&window, sourceCodeLink(), LinkAsked::ByUser);
        QTRY_VERIFY(box());
        QDialog* d = box();
        auto *more = d->findChild<QPushButton*>("more"), *cancel = d->findChild<QPushButton*>("cancel"), *confirm = d->findChild<QPushButton*>("confirm");
        QVERIFY(more->geometry().right() < cancel->geometry().left() && cancel->geometry().right() < confirm->geometry().left());
        // no empty space above the buttons: the window is as high as its texts need
        QCOMPARE(d->height(), d->layout()->heightForWidth(d->width()));
        QVERIFY(cancel->geometry().left() - more->geometry().right() > confirm->geometry().left() - cancel->geometry().right());  // apart from the two
        QString said;
        bool wide = false;
        QTimer::singleShot(100, d, [&] {
            QWidget* info = QApplication::activeModalWidget();
            if (info && info->objectName() == QLatin1String("doa_info")) {
                auto* label = info->findChild<QLabel*>("text");
                said = label->text();
                wide = label->width() >= label->fontMetrics().averageCharWidth() * 60;
                info->close();
            }
        });
        more->click();
        QVERIFY2(said.contains("yamakoglu.com") && said.endsWith(QString::fromUtf8("Hüseyin Yamakoğlu")), qPrintable(said));
        QVERIFY(wide);  // a long text is no tall, narrow window
        QCOMPARE(box(), d);  // the question is still open
        QCOMPARE(found.answers, 0);
        press(d, "cancel");
    }

    void aLongAddressIsShownWholeAndKeepsTheWindowNarrow()
    {
        FakeServer s;
        QWidget window;
        const QByteArray address = "https://example.org/" + QByteArray(270, 'a');
        FakeLinks links(sourceCodeLink(), address);
        Found found;
        found.look(&window, sourceCodeLink(), LinkAsked::ByUser);
        QTRY_VERIFY(box());
        QCOMPARE(text(box(), "offered"), QString(address));
        QCOMPARE(box()->width(), box()->minimumWidth());
        press(box(), "cancel");
    }

    void theButtonsOfTheGeneralPage()
    {
        FakeServer s;
        Browser browser;
        GeneralPage page;
        press(&page, "site");
        QCOMPARE(browser.opened, QStringList(developerSite()));  // the server itself: nothing to ask
        FakeLinks links(sourceCodeLink(), kMoved);
        links.addresses["/r/github"] = profileLink().own.toLatin1();
        press(&page, "profile");
        QTRY_COMPARE(browser.opened.size(), 2);
        QCOMPARE(browser.opened.last(), QString("https://github.com/huseyinymk"));
        auto* source = page.findChild<QPushButton*>("sourceCode");
        source->click();
        QVERIFY(!source->isEnabled());
        QTRY_VERIFY(box());
        press(box(), "confirm");
        QCOMPARE(browser.opened.last(), QString(kMoved));
        QVERIFY(source->isEnabled());
    }
};
DOA_TEST(MovedLinksTests)

#include "test_moved_links.moc"
