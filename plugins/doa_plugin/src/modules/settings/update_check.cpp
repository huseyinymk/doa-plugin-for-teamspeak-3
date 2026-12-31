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
#include "modules/settings/update_check.h"

#include "core/crash_guard.h"
#include "core/general_settings.h"
#include "core/logger.h"
#include "core/settings_store.h"
#include "core/web_request.h"
#include "modules/settings/moved_links.h"
#include "modules/settings/update_install.h"
#include "plugin_info.h"
#include "ui/settings_window.h"
#include "ui/update_window.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>

namespace doa {
namespace {
constexpr int kFirstLookMs = 3 * 60 * 1000;  // TeamSpeak has started and connected by then
constexpr int kLookMs = 60 * 60 * 1000;      // without an answer (no network yet) the next look asks again
constexpr qint64 kDaySecs = 24 * 60 * 60;
constexpr int kTimeoutMs = 15000;
constexpr qint64 kAnswerMax = 1024 * 1024;
}  // namespace

void askNewestVersion(QObject* owner, const QString& address, std::function<void(const NewestVersion&)> done)
{
    auto* manager = new QNetworkAccessManager(owner);
    // Test seam: the unit tests and the dev testkit answer themselves
    const QVariant test = qApp->property("doa_updates_url");
    QNetworkRequest request = webRequest(QUrl(test.isValid() ? test.toString() : address));
    request.setTransferTimeout(kTimeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setRawHeader("Accept", "application/vnd.github+json");
    QNetworkReply* reply = manager->get(request);
    QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > kAnswerMax)
            reply->abort();
    });
    QObject::connect(reply, &QNetworkReply::finished, reply, [manager, reply, address, done = std::move(done)] {
        manager->deleteLater();  // with the reply
        CrashGuard::run(nullptr, "update check", [&] {
            if (reply->error() != QNetworkReply::NoError)
                return done({QString(), QString(), reply->errorString(), QString(), {}});
            const QByteArray said = reply->readAll();
            const QString version = newestVersion(said);
            done({version, downloadPage(address, said), version.isEmpty() ? QStringLiteral("the answer names no version") : QString(), releaseNotes(said), releasePackage(address, said)});
        });
    });
}

void rememberAboutUpdates(const QString& key, const QJsonValue& value)
{
    SettingsStore& store = Plugin::instance().settings();
    QJsonObject global = store.global();
    QJsonObject updates = global.value(QStringLiteral("updates")).toObject();
    updates[key] = value;
    global[QStringLiteral("updates")] = updates;
    store.setGlobal(global);
    store.save();
}

void UpdateCheckModule::init()
{
    removeOldPlugin(installTarget());
    onTimeout(timer_, this, [this] {
        timer_.start(kLookMs);
        look();
    });
    timer_.start(kFirstLookMs);
}

void UpdateCheckModule::look()
{
    SettingsStore& store = Plugin::instance().settings();
    // settings that could not be read: it may be switched off in them
    if (looking_ || !store.globalRead() || !GeneralSettings::load(store).updateCheck)
        return;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const QJsonObject updates = store.global().value(QStringLiteral("updates")).toObject();
    const qint64 last = static_cast<qint64>(updates.value(QStringLiteral("lookedAt")).toDouble());
    if (last <= now && now - last < kDaySecs)  // (a time ahead of now: the clock was set back since)
        return;
    looking_ = true;
    findLink(mainWindowWidget(), this, updatesLink(), LinkAsked::ByTimer, [this, now](const QString& address, bool) {
        askNewestVersion(this, address, [this, now](const NewestVersion& newest) {
            looking_ = false;
            if (newest.version.isEmpty()) {
                logInfo(QStringLiteral("update_check"), QStringLiteral("no answer: %1").arg(newest.error));
                return;
            }
            rememberAboutUpdates(QStringLiteral("lookedAt"), static_cast<double>(now));
            logInfo(QStringLiteral("update_check"), QStringLiteral("newest version: %1").arg(newest.version));
            const QString skipped = Plugin::instance().settings().global().value(QStringLiteral("updates")).toObject().value(QStringLiteral("skipped")).toString();
            if (isNewerVersion(newest.version, QStringLiteral(PLUGIN_VERSION)) && newest.version != skipped)
                showUpdateWindow(newest, false);
        });
    });
}

}  // namespace doa
