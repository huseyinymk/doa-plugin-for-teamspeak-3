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

#include "core/module.h"
#include "core/modules.h"
#include "ui/away_page.h"
#include "ui/chat_logger_page.h"
#include "ui/friends_page.h"
#include "ui/recording_alert_page.h"
#include "ui/settings_window.h"

#include <QCheckBox>
#include <QLabel>
#include <QtTest>
#include <memory>
#include <vector>

using namespace doa;

class PageOrderTests : public QObject {
    Q_OBJECT
  private slots:
    void pagesInPriorityOrder()
    {
        // Grouped by kind: general things, protection, notifications, status, tools, appearance.
        for (const auto& m : createModules())
            m->init();
        const QStringList expected{QStringLiteral("General"),          QStringLiteral("Trusted List"),
                                   QStringLiteral("Anti Move"),        QStringLiteral("Stay Away"),        QStringLiteral("Anti Channel Join"),
                                   QStringLiteral("Spam Blocker"),     QStringLiteral("Recording Alert"),
                                   QStringLiteral("Channel Notifier"), QStringLiteral("Friend Notifier"),
                                   QStringLiteral("Away and Auto Reply"),
                                   QStringLiteral("Chat Logger"),      QStringLiteral("Extra Info"),
                                   QStringLiteral("Themes")};
        QCOMPARE(SettingsWindow::pageTitles(), expected);
    }

    void longTextsWrapInsteadOfWideningTheWindow()
    {
        // the settings window grows to a page's size hint: a long one-line label or check box makes it very wide
        const std::vector<std::unique_ptr<QWidget>> pages = [] {
            std::vector<std::unique_ptr<QWidget>> v;
            v.emplace_back(new AwayPage);
            v.emplace_back(new FriendsPage);
            v.emplace_back(new RecordingAlertPage);
            v.emplace_back(new ChatLoggerPage);
            return v;
        }();
        for (QLabel* l : pages.front()->findChildren<QLabel*>())
            if (l->objectName() == QLatin1String("afkServer"))
                QCOMPARE(l->textFormat(), Qt::PlainText);  // a server name like "<b>x" is no markup
        QVERIFY(pages.front()->findChild<QLabel*>("afkServer"));
        for (const auto& page : pages) {
            for (QLabel* l : page->findChildren<QLabel*>())
                QVERIFY2(l->wordWrap() || l->text().size() <= 60, qPrintable(l->text()));
            for (QCheckBox* c : page->findChildren<QCheckBox*>())
                QVERIFY2(c->text().size() <= 70, qPrintable(c->text()));
        }
    }
};
DOA_TEST(PageOrderTests)
#include "test_pages.moc"
