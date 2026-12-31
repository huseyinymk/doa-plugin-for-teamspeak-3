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

#include "core/crash_guard.h"
#include "core/module.h"

#include <QList>

namespace doa {

// Delivers events to modules; disabled modules are skipped, every call is wrapped by CrashGuard.
class EventBus {
  public:
    void add(Module* m) { modules_.append(m); }
    const QList<Module*>& modules() const { return modules_; }

    template <class F> void each(const char* what, F fn)
    {
        const auto snapshot = modules_;
        for (Module* m : snapshot)
            if (m->enabled())
                CrashGuard::run(m, what, [&] { fn(m); });
    }

  private:
    QList<Module*> modules_;
};

}  // namespace doa
