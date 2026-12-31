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
#include "core/crash_guard.h"

#include "core/logger.h"
#include "core/module.h"
#include "core/hub.h"
#include "core/plugin.h"
#include "logic/i18n.h"

#include <QTimer>
#include <exception>

namespace doa::CrashGuard {

bool run(Module* module, const char* what, const std::function<void()>& fn)
{
    QString error;
    try {
        fn();
        return true;
    } catch (const std::exception& e) {
        error = QString::fromUtf8(e.what());
    } catch (...) {
        error = QStringLiteral("unknown exception");
    }
    const QString id = module ? module->id() : QStringLiteral("core");
    QString notice;
    if (module) {
        Logger::log(Logger::Level::Error, id, QStringLiteral("%1 failed: %2. Module disabled.").arg(QString::fromUtf8(what), error));
        module->setDisabledByGuard(error);
        notice = i18n("Module '%1' was disabled after an error. See the DOA Plugin log.").arg(id);
    } else {
        Logger::log(Logger::Level::Error, id, QStringLiteral("%1 failed: %2.").arg(QString::fromUtf8(what), error));
        notice = i18n("An error occurred (%1). See the DOA Plugin log.").arg(QString::fromUtf8(what));
    }
    // not printed right here: this may run inside a synchronous TeamSpeak callback
    QMetaObject::invokeMethod(runtimeParent(), [notice] { printToTab(notice); }, Qt::QueuedConnection);
    return false;
}

}  // namespace doa::CrashGuard

namespace doa {

void Module::setDisabledByGuard(const QString& why)
{
    disabledReason_ = why.isEmpty() ? QStringLiteral("unknown error") : why;
    // a disabled module must not keep acting through its own timers or settings signals
    for (QTimer* t : findChildren<QTimer*>(QString(), Qt::FindDirectChildrenOnly))
        t->stop();
    QObject::disconnect(&Hub::instance(), nullptr, this, nullptr);
}

}  // namespace doa
