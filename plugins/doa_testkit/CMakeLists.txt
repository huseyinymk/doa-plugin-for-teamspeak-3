# DOA Plugin for TeamSpeak 3 - mass actions, protection, tools and themes
# Copyright (C) 2026, 2027 Hüseyin Yamakoğlu <huseyin@yamakoglu.com>
#
# This file is part of DOA Plugin for TeamSpeak 3.
#
# DOA Plugin for TeamSpeak 3 is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, version 3.
#
# DOA Plugin for TeamSpeak 3 is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with DOA Plugin for TeamSpeak 3.  If not, see <https://www.gnu.org/licenses/>.
#
# SPDX-License-Identifier: GPL-3.0-only
# DEV ONLY: drives the real TeamSpeak client for end-to-end tests (never shipped to anyone).
add_ts3_plugin(doa_testkit
    NAME "DOA Testkit"
    VERSION 0.1.0
    DESCRIPTION "Development test driver for DOA Plugin (local test server only)."
    QT
    NO_PACKAGE
    SOURCES src/main.cpp src/driver.cpp src/driver.h)
target_include_directories(doa_testkit PRIVATE src)

# The testkit against a TeamSpeak made of Qt widgets and fake functions.
find_package(Qt5 5.15 REQUIRED COMPONENTS Test)
add_executable(doa_testkit_tests tests/test_driver.cpp tests/fake_teamspeak.h src/main.cpp src/driver.cpp src/driver.h)
ts3_apply_qt(doa_testkit_tests)
target_include_directories(doa_testkit_tests PRIVATE src tests "${CMAKE_CURRENT_BINARY_DIR}/doa_testkit_generated")
target_link_libraries(doa_testkit_tests PRIVATE ts3::pluginsdk Qt5::Widgets Qt5::Test)
target_compile_options(doa_testkit_tests PRIVATE /W4)
set_target_properties(doa_testkit_tests PROPERTIES FOLDER "tests")
add_test(NAME dev_scripts
    COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/scripts/tests/dev-scripts.tests.ps1")
add_test(NAME doa_testkit_tests COMMAND doa_testkit_tests)
set_tests_properties(doa_testkit_tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${TS3_QT_BIN};QT_QPA_PLATFORM=set:offscreen;QT_PLUGIN_PATH=set:${TS3_QT_PLUGINS};QTEST_FUNCTION_TIMEOUT=set:60000")
