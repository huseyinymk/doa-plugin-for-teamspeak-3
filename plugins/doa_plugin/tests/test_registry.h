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
// Minimal QtTest registry: each test_*.cpp registers its test class with DOA_TEST(ClassName).
#pragma once

#include <QObject>
#include <functional>
#include <memory>
#include <vector>

namespace doatest {

struct Test {
    const char* name;  // the class name
    std::function<std::unique_ptr<QObject>()> make;
};

inline std::vector<Test>& registry()
{
    static std::vector<Test> r;
    return r;
}

struct Registrar {
    explicit Registrar(Test t) { registry().push_back(std::move(t)); }
};

}  // namespace doatest

#define DOA_TEST(Class) static doatest::Registrar doa_registrar_##Class({#Class, [] { return std::unique_ptr<QObject>(new Class); }});
