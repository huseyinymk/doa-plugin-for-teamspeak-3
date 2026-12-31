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
#pragma once

#include "core/plugin.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QThread>
#include <functional>

namespace doa {

// Runs fn on the Qt GUI thread: immediately if already there, otherwise queued.
// The queued call is posted to runtimeParent(), a DLL-owned object deleted in ts3plugin_shutdown: deleting it drops
// the posted call, so nothing queued here can run after the DLL is unloaded (qApp would keep it).
inline void runOnGui(std::function<void()> fn)
{
    QCoreApplication* app = QCoreApplication::instance();
    if (!app || QThread::currentThread() == app->thread()) {
        fn();
        return;
    }
    postToRuntime(std::move(fn));
}

}  // namespace doa
