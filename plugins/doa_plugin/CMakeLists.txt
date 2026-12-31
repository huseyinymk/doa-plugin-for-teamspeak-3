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
set(DOA_VERSION 1.0.1)

# --- The plugin DLL: only the exports, the real code is in doa_core ---
add_ts3_plugin(doa_plugin
    NAME "DOA Plugin for TeamSpeak 3"
    VERSION ${DOA_VERSION}
    DESCRIPTION "All-in-one toolkit for TeamSpeak 3: mass actions, protection, chat log, notifications, info tools and themes. License: GPL-3.0-only."
    QT
    SOURCES src/exports.cpp)

# --- doa_core: everything else (shared with the tests) ---
file(GLOB_RECURSE DOA_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/logic/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/logic/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/modules/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/modules/*.h")
add_library(doa_core STATIC ${DOA_CORE_SOURCES})
ts3_apply_qt(doa_core)
# Theme templates and color roles, compiled in as Qt resources (registered by Q_INIT_RESOURCE(themes)).
# (AUTORCC finds rcc through the Qt5::rcc target; qt5_add_resources would need Qt's variables in this directory scope)
get_target_property(_doa_rcc Qt5::rcc IMPORTED_LOCATION)
if(NOT _doa_rcc)
    get_target_property(_doa_rcc Qt5::rcc IMPORTED_LOCATION_RELEASE)
endif()
set_target_properties(Qt5::rcc PROPERTIES IMPORTED_LOCATION_DEBUG "${_doa_rcc}" IMPORTED_LOCATION_RELEASE "${_doa_rcc}")
set_target_properties(doa_core PROPERTIES AUTORCC ON)
target_sources(doa_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources/themes/themes.qrc"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/logo/logo.qrc"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/i18n/i18n.qrc")
target_include_directories(doa_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/doa_plugin_generated")
# Qt5Network, Qt5Svg and Qt5Sql (+ sqldrivers/qsqlite) ship with TeamSpeak; crypt32 = DPAPI for saved passwords.
find_package(Qt5 5.15 REQUIRED COMPONENTS Network Sql Svg)
target_link_libraries(doa_core PUBLIC ts3::pluginsdk Qt5::Widgets Qt5::Network Qt5::Sql Qt5::Svg crypt32 wtsapi32)
target_compile_options(doa_core PRIVATE /W4)
# rcc writes each resource's absolute path into a comment of qrc_themes.cpp in Latin-1; with a non-ASCII letter in
# the checkout path (a Windows user name) /utf-8 then warns C4828 about that comment only.
target_compile_options(doa_core PRIVATE /wd4828)
set_target_properties(doa_core PROPERTIES FOLDER "plugins")
target_link_libraries(doa_plugin PRIVATE doa_core)

# --- Unit tests (QtTest, without TeamSpeak) ---
find_package(Qt5 5.15 REQUIRED COMPONENTS Test)
file(GLOB DOA_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
add_executable(doa_tests ${DOA_TEST_SOURCES})
ts3_apply_qt(doa_tests)
target_link_libraries(doa_tests PRIVATE doa_core Qt5::Test)
# Qt 5.15's QVector uses an MSVC extension that the compiler warns about since 17.8 (STL4043): nothing of ours
target_compile_definitions(doa_tests PRIVATE _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING "DOA_REPOSITORY=\"${CMAKE_SOURCE_DIR}\"")
target_include_directories(doa_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")
set_target_properties(doa_tests PROPERTIES FOLDER "tests")

# every text of the interface is translated, and no translation lost a placeholder
add_test(NAME translations
    COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/scripts/update-translations.ps1" -Check)
foreach(_part RANGE 1 4)  # four parts, run side by side
    add_test(NAME doa_tests_${_part} COMMAND doa_tests)
    set_tests_properties(doa_tests_${_part} PROPERTIES
        # a test left waiting on a modal dialog fails after 60 s instead of QtTest's 5 minutes
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${TS3_QT_BIN};QT_QPA_PLATFORM=set:offscreen;QT_PLUGIN_PATH=set:${TS3_QT_PLUGINS};QTEST_FUNCTION_TIMEOUT=set:60000;DOA_TEST_PART=set:${_part}/4")
endforeach()
