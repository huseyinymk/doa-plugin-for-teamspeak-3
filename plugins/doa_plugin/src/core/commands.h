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

#include <QString>
#include <functional>

namespace doa {

// "/doa <subcommand>" chat commands: help, version, diag, cancel, and those of the modules (theme). The subcommand is
// not case-sensitive.
class Commands {
  public:
    using Output = std::function<void(const QString&)>;
    explicit Commands(Output out) : out_(std::move(out)) {}

    void setCancelHandler(std::function<void()> h) { cancel_ = std::move(h); }
    // Extra handler for module commands (args: the subcommand in lower case, then the rest as typed); returns true if
    // handled. A new module command also belongs in help().
    void setFallback(std::function<bool(uint64, const QStringList&)> f) { fallback_ = std::move(f); }

    // Always returns true ("/doa ..." is ours); unknown subcommands print help.
    bool handle(uint64 sch, const QString& command);

  private:
    void help();
    void diag();
    Output out_;
    std::function<void()> cancel_;
    std::function<bool(uint64, const QStringList&)> fallback_;
};

}  // namespace doa
