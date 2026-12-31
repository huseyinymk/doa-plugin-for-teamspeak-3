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

#include "modules/settings/update_install.h"

#include "core/crash_guard.h"
#include "core/logger.h"
#include "core/plugin.h"
#include "core/settings_store.h"
#include "core/web_request.h"
#include "logic/i18n.h"
#include "ui/settings_window.h"

#include <QAction>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QNetworkReply>

#include <windows.h>

namespace doa {
namespace {
constexpr int kTimeoutMs = 30000;  // without a byte
constexpr int kInstallMs = 60000;
QString g_installed;

QByteArray sha256(const QByteArray& data) { return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex(); }
QByteArray sha256Of(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? sha256(f.readAll()) : QByteArray();
}

QAction* quitAction(const QList<QAction*>& actions)
{
    for (QAction* a : actions) {
        if (a->menu()) {
            if (QAction* found = quitAction(a->menu()->actions()))
                return found;
        } else if (a->shortcut() == QKeySequence(QStringLiteral("Ctrl+Q"))) {  // (its text is in TeamSpeak's language)
            return a;
        }
    }
    return nullptr;
}
}  // namespace

InstallTarget installTarget()
{
    HMODULE module = nullptr;
    wchar_t path[MAX_PATH * 4] = {};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&g_installed), &module);
    GetModuleFileNameW(module, path, static_cast<DWORD>(std::size(path)) - 1);
    const QString data = Plugin::instance().ready() ? Plugin::instance().settings().dir() : QDir::tempPath();
    return {QCoreApplication::applicationDirPath() + QStringLiteral("/package_inst.exe"), QDir::fromNativeSeparators(QString::fromWCharArray(path)), data + QStringLiteral("/update")};
}

QString installedVersion() { return g_installed; }

void removeOldPlugin(const InstallTarget& target) { QFile::remove(target.plugin + QStringLiteral(".old")); }

UpdateInstaller::UpdateInstaller(InstallTarget target, QObject* parent) : QObject(parent), target_(std::move(target))
{
    connect(&installer_, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, [this](int code, QProcess::ExitStatus status) { installerEnded(status == QProcess::NormalExit && code == 0); });
    connect(&installer_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            installerEnded(false);
    });
}

UpdateInstaller::~UpdateInstaller()
{
    done_ = nullptr;
    if (installer_.state() != QProcess::NotRunning && !installer_.waitForFinished(10000)) {
        installer_.kill();
        installer_.waitForFinished(1000);
    }
}

QString UpdateInstaller::packageFile() const { return target_.folder + QStringLiteral("/doa_plugin-%1.ts3_plugin").arg(version_); }

void UpdateInstaller::start(const QString& version, const ReleasePackage& package, std::function<void(const QString&)> done)
{
    version_ = version;
    done_ = std::move(done);
    QUrl url(package.address);
    if (const QVariant test = qApp->property("doa_updates_url"); test.isValid()) {  // (the test seam of askNewestVersion())
        const QUrl own(test.toString());
        url.setScheme(own.scheme());
        url.setHost(own.host());
        url.setPort(own.port());
    }
    QNetworkRequest request = webRequest(url);
    request.setTransferTimeout(kTimeoutMs);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);  // GitHub keeps the files on another host
    QNetworkReply* reply = web_.get(request);
    connect(reply, &QNetworkReply::readyRead, reply, [reply, package] {
        if (reply->bytesAvailable() > package.size)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, package] {
        reply->deleteLater();
        CrashGuard::run(nullptr, "update", [&] {
            const bool tooLong = reply->bytesAvailable() > package.size;
            if (reply->error() != QNetworkReply::NoError && !tooLong)
                return fail(reply->errorString());
            const QByteArray data = reply->readAll();
            if (data.size() != package.size || sha256(data) != package.sha256)
                return fail(I18N_NOOP("the downloaded file is not the published one"));
            QFile file(packageFile());
            if (!QDir().mkpath(target_.folder) || !file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.flush())
                return fail(I18N_NOOP("Could not write %1"), file.fileName());
            file.close();
            install();
        });
    });
}

// The DLL that TeamSpeak has loaded cannot be replaced, but it can be renamed. A copy takes its place, and that one the installer
// can replace: at every moment there is a plugin for TeamSpeak's next start.
void UpdateInstaller::install()
{
    // an old one that cannot be removed is the loaded one: something was installed before in this session
    if (!QFile::exists(oldPlugin()) || QFile::remove(oldPlugin())) {
        if (!QFile::rename(target_.plugin, oldPlugin()))
            return fail(I18N_NOOP("Could not write %1"), target_.plugin);
        if (!QFile::copy(oldPlugin(), target_.plugin)) {
            QFile::rename(oldPlugin(), target_.plugin);
            return fail(I18N_NOOP("Could not write %1"), target_.plugin);
        }
    }
    after(kInstallMs, [this] { installer_.kill(); }, this);
    installer_.start(target_.installer, {QStringLiteral("-silent"), QDir::toNativeSeparators(packageFile())});
}

void UpdateInstaller::installerEnded(bool ok)
{
    const QByteArray old = sha256Of(oldPlugin()), now = sha256Of(target_.plugin);
    if (ok && !now.isEmpty() && now != old) {
        g_installed = version_;
        logInfo(QStringLiteral("update"), QStringLiteral("version %1 is installed, TeamSpeak uses it after a restart").arg(version_));
        return finish(QString());
    }
    logWarning(QStringLiteral("update"), QStringLiteral("TeamSpeak's installer: %1, exit code %2: %3")
                                             .arg(installer_.errorString(), QString::number(installer_.exitCode()), QString::fromLocal8Bit(installer_.readAllStandardError()).simplified()));
    if (now != old) {
        QFile::remove(target_.plugin);
        QFile::copy(oldPlugin(), target_.plugin);
        g_installed.clear();  // (one that was installed before in this session is gone with it)
    }
    fail(I18N_NOOP("TeamSpeak's installer did not install it"));
}

void UpdateInstaller::fail(const QString& english, const QString& file)
{
    const auto with = [&](QString text) { return text.replace(QLatin1String("%1"), QDir::toNativeSeparators(file)); };
    logWarning(QStringLiteral("update"), QStringLiteral("version %1 was not installed: %2").arg(version_, with(english)));
    finish(with(i18n(english)));
}

void UpdateInstaller::finish(const QString& error)
{
    QDir(target_.folder).removeRecursively();
    if (const auto done = std::exchange(done_, nullptr))
        done(error);  // may delete this object
}

QString optionsForRestart(const QStringList& arguments)
{
    QStringList options;
    for (QString a : arguments.mid(1)) {
        if (!a.startsWith(QLatin1Char('-')))
            continue;
        if (a.contains(QLatin1Char(' '))) {
            if (a.endsWith(QLatin1Char('\\')))
                a += QLatin1Char('\\');  // or it would belong to the quote behind it
            a = QLatin1Char('"') + a + QLatin1Char('"');
        }
        options << a;
    }
    return options.join(QLatin1Char(' '));
}

bool restartTeamSpeak()
{
    auto* window = qobject_cast<QMainWindow*>(mainWindowWidget());
    QAction* quit = window ? quitAction(window->menuBar()->actions()) : nullptr;
    if (!quit)
        return false;
    // Somebody has to wait until TeamSpeak is gone: Windows' own PowerShell. The values are no part of the command, so nothing in
    // them can be taken for one. When TeamSpeak does not quit (it asks, and the answer is no), nothing is started.
    QProcess helper;
    QProcessEnvironment values = QProcessEnvironment::systemEnvironment();
    values.insert(QStringLiteral("DOA_WAIT"), QString::number(QCoreApplication::applicationPid()));
    values.insert(QStringLiteral("DOA_START"), QDir::toNativeSeparators(QCoreApplication::applicationFilePath()));
    values.insert(QStringLiteral("DOA_OPTIONS"), optionsForRestart(QCoreApplication::arguments()));
    helper.setProcessEnvironment(values);
    helper.setProgram(qEnvironmentVariable("SystemRoot") + QStringLiteral("\\System32\\WindowsPowerShell\\v1.0\\powershell.exe"));
    helper.setArguments({QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-Command"),
                         QStringLiteral("$p = Get-Process -Id $env:DOA_WAIT -ErrorAction SilentlyContinue; "
                                        "if (-not $p -or $p.WaitForExit(60000)) { "
                                        "$o = @{}; if ($env:DOA_OPTIONS) { $o.ArgumentList = $env:DOA_OPTIONS }; "
                                        "Start-Process -FilePath $env:DOA_START @o }")});
    if (!helper.startDetached())
        return false;
    logInfo(QStringLiteral("update"), QStringLiteral("TeamSpeak restarts"));
    QMetaObject::invokeMethod(quit, "trigger", Qt::QueuedConnection);  // no window of the plugin is on the stack when TeamSpeak unloads it
    return true;
}

}  // namespace doa
