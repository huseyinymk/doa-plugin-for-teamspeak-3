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
#include "ui/server_tabs.h"

#include "core/plugin.h"
#include "ui/settings_window.h"

#include <QList>
#include <QPointer>
#include <QTabWidget>

namespace doa {

namespace {
int g_search = 0;  // the newest search; an older one still waiting stops

constexpr int kFollowMs = 15;  // TeamSpeak's time to follow a tab change (it does so from its event loop)

struct Search {
    uint64 sch = 0;
    int number = 0;
    QList<QPointer<QTabWidget>> widgets;  // still to look through; the first one now
    int before = 0;                       // the tab of the first one to go back to when none matches
    QPointer<QObject> context;
    std::function<void(bool)> done;

    void finish(bool found) const
    {
        if (context && done)
            done(found);
    }
};

// TeamSpeak does not say which tab belongs to which connection: select each until the current one matches.
void tryTab(Search s, int index)
{
    while (!s.widgets.isEmpty() && (!s.widgets.first() || index >= s.widgets.first()->count())) {
        if (s.widgets.first())
            s.widgets.first()->setCurrentIndex(s.before);
        s.widgets.removeFirst();
        index = 0;
        if (!s.widgets.isEmpty() && s.widgets.first())
            s.before = s.widgets.first()->currentIndex();
    }
    if (s.widgets.isEmpty()) {
        s.finish(false);
        return;
    }
    s.widgets.first()->setCurrentIndex(index);
    after(kFollowMs, [s, index] {
        if (s.number != g_search)
            return;
        if (ts3().getCurrentServerConnectionHandlerID() == s.sch)
            s.finish(true);
        else
            tryTab(s, index + 1);
    });
}
}  // namespace

void activateServerTab(uint64 sch, QObject* context, std::function<void(bool)> done)
{
    Search s;
    s.sch = sch;
    s.number = ++g_search;
    s.context = context;
    s.done = std::move(done);
    const bool known = ts3().getCurrentServerConnectionHandlerID != nullptr;
    if (known && ts3().getCurrentServerConnectionHandlerID() != sch)
        if (QWidget* mw = mainWindowWidget())
            for (QTabWidget* tw : mw->findChildren<QTabWidget*>())
                if (qstrcmp(tw->metaObject()->className(), "ServerViewManager") == 0)
                    s.widgets.append(tw);
    if (!s.widgets.isEmpty()) {
        s.before = s.widgets.first()->currentIndex();
        tryTab(s, 0);
        return;
    }
    // in front already, or no tabs to look through
    const bool found = known && ts3().getCurrentServerConnectionHandlerID() == sch;
    after(0, [s, found] {
        if (s.number == g_search)
            s.finish(found);
    });
}

}  // namespace doa
