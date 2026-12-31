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
#include "modules/settings/moved_links.h"

#include "core/crash_guard.h"
#include "core/logger.h"
#include "core/plugin.h"
#include "core/settings_store.h"
#include "plugin_info.h"
#include "ui/dialogs.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QTimer>
#include <QWidget>

namespace doa {
namespace {
constexpr int kPatienceMs = 3000;

QUrl questionUrl(const ProjectLink& link)
{
    // Test seam: the unit tests and the dev testkit answer themselves
    const QVariant test = qApp->property("doa_links_url");
    return QUrl((test.isValid() ? test.toString() : linkServer()) + link.name);
}

// global.json: "links": {"<name>": {"own", "confirmed", "refused"}}. Another own address (a new version of the plugin): all of it is old.
QJsonObject remembered(const ProjectLink& link)
{
    const QJsonObject o = Plugin::instance().settings().global().value(QStringLiteral("links")).toObject().value(link.name).toObject();
    return o.value(QStringLiteral("own")).toString() == link.own ? o : QJsonObject();
}

void remember(const ProjectLink& link, const QString& confirmed, const QString& refused)
{
    const QJsonObject o{{QStringLiteral("own"), link.own}, {QStringLiteral("confirmed"), confirmed}, {QStringLiteral("refused"), refused}};
    if (remembered(link) == o)
        return;
    SettingsStore& store = Plugin::instance().settings();
    QJsonObject global = store.global();
    QJsonObject links = global.value(QStringLiteral("links")).toObject();
    links[link.name] = o;
    global[QStringLiteral("links")] = links;
    store.setGlobal(global);
    store.save();
}
}  // namespace

void askLinkServer(QObject* owner, const ProjectLink& link, std::function<void(const QString&)> done)
{
    auto* manager = new QNetworkAccessManager(owner);
    QNetworkRequest request(questionUrl(link));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);  // the address is read, not opened
    request.setRawHeader("User-Agent", "DOA-Plugin/" PLUGIN_VERSION);
    request.setRawHeader("Accept-Language", "en");  // Qt would send the language of Windows
    QNetworkReply* reply = manager->get(request);
    QTimer::singleShot(kPatienceMs, reply, [reply] { reply->abort(); });  // in all, however slowly it answers
    QObject::connect(reply, &QNetworkReply::finished, reply, [manager, reply, name = link.name, done = std::move(done)] {
        manager->deleteLater();  // with the reply
        CrashGuard::run(nullptr, "project link", [&] {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QString address = status >= 300 && status < 400 ? acceptedAddress(QString::fromLatin1(reply->rawHeader("Location"))) : QString();
            if (address.isEmpty())
                logInfo(QStringLiteral("links"), QStringLiteral("no usable answer about %1 (status %2)").arg(name).arg(status));
            done(address);
        });
    });
}

QString knownAddress(const ProjectLink& link)
{
    const QString confirmed = acceptedAddress(remembered(link).value(QStringLiteral("confirmed")).toString());
    return confirmed.isEmpty() ? link.own : confirmed;
}

void findLink(QWidget* parent, QObject* context, const ProjectLink& link, LinkAsked by, std::function<void(const QString&, bool)> done)
{
    askLinkServer(context, link, [parent = QPointer<QWidget>(parent), context, link, by, done = std::move(done)](const QString& said) {
        const QString known = knownAddress(link);
        if (!said.isEmpty() && sameAddress(said, link.own)) {
            if (!remembered(link).isEmpty())
                remember(link, QString(), QString());  // back where it was
            done(link.own, false);
        } else if (said.isEmpty() || sameAddress(said, known) ||
                   (by == LinkAsked::ByTimer && sameAddress(said, remembered(link).value(QStringLiteral("refused")).toString()))) {
            done(known, false);
        } else {
            logInfo(QStringLiteral("links"), QStringLiteral("%1 leads to %2 now, known is %3: the user is asked").arg(link.name, said, known));
            askMovedLinkLater(parent, pageOf(known), pageOf(said), context, [link, said, known, done](bool confirmed) {
                remember(link, confirmed ? said : known, confirmed ? QString() : said);
                done(confirmed ? said : known, !confirmed);
            });
        }
    });
}

void openLink(QWidget* parent, const ProjectLink& link, std::function<void()> finished)
{
    findLink(parent, parent, link, LinkAsked::ByUser, [finished = std::move(finished)](const QString& address, bool refused) {
        if (!refused)
            QDesktopServices::openUrl(QUrl(address));
        if (finished)
            finished();
    });
}

}  // namespace doa
