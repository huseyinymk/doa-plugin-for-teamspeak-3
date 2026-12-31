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
#include "core/mic_control.h"

#include "core/plugin.h"

#include <QHash>
#include <memory>

namespace doa {

namespace {
QHash<uint64, std::shared_ptr<MicArbiter>>& arbiters()
{
    static QHash<uint64, std::shared_ptr<MicArbiter>> all;
    return all;
}
}  // namespace

void releaseAllMicArbiters()
{
    for (const auto& a : std::as_const(arbiters()))
        a->releaseAll();
}

MicArbiter& micArbiter(uint64 sch)
{
    auto& a = arbiters()[sch];
    if (!a)
        a = std::make_shared<MicArbiter>(
            [sch] {
                int v = 0;
                return ts3().getClientSelfVariableAsInt && ts3().getClientSelfVariableAsInt(sch, CLIENT_INPUT_MUTED, &v) == ERROR_ok && v != 0;
            },
            [sch](bool on) {
                if (ts3().setClientSelfVariableAsInt && ts3().setClientSelfVariableAsInt(sch, CLIENT_INPUT_MUTED, on ? 1 : 0) == ERROR_ok)
                    ts3().flushClientSelfUpdates(sch, nullptr);
            });
    return *a;
}

}  // namespace doa
