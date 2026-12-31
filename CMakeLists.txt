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
cmake_minimum_required(VERSION 3.22)

project(ts3_addons
    DESCRIPTION "TeamSpeak 3 client plugins"
    LANGUAGES C CXX)

if(NOT WIN32)
    message(WARNING "This project is set up for Windows (TeamSpeak 3 win64 client).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Static CRT (/MT): the plugin DLL also loads for users without the VC++ Redistributable.
    # A plugin that uses Qt needs "MultiThreadedDLL" (/MD) for its target.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    # Source files are UTF-8; TeamSpeak expects all text in UTF-8.
    # /MP: the files of a target are compiled side by side.
    add_compile_options(/utf-8 /MP
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>)
    add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
endif()

# All DLLs go into one folder: build/bin/<Config>/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Default plugin author (each plugin can override it with AUTHOR)
set(TS3_PLUGIN_DEFAULT_AUTHOR "Hüseyin Yamakoğlu" CACHE STRING "Default plugin author")

option(TS3_BUILD_SDK_SAMPLE "Also build the official SDK test plugin (for reference)" OFF)

# Qt 5.15.2 msvc2019_64 (the same version as TeamSpeak 3.6.2), under third_party/qt5.
set(Qt5_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qt5/5.15.2/msvc2019_64/lib/cmake/Qt5" CACHE PATH "Qt5 CMake dir")
if(NOT EXISTS "${Qt5_DIR}/Qt5Config.cmake")  # (find_package would leave Qt5_DIR-NOTFOUND in the cache, and fail again once Qt is there)
    message(FATAL_ERROR "Qt 5.15.2 is missing in ${Qt5_DIR}. Get it with: aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64 (see README.md)")
endif()
set(TS3_QT_BIN "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qt5/5.15.2/msvc2019_64/bin")
set(TS3_QT_PLUGINS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qt5/5.15.2/msvc2019_64/plugins")
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release)

enable_testing()

include(cmake/TS3Plugin.cmake)

# Symbol archive pruning (cmake/archive_symbols.cmake) keeps the newest builds by version number and time.
add_test(NAME archive_symbols_prune
    COMMAND "${CMAKE_COMMAND}" "-DSCRIPT=${CMAKE_CURRENT_SOURCE_DIR}/cmake/archive_symbols.cmake"
            "-DWORK=${CMAKE_BINARY_DIR}/test-archive-symbols"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/tests/archive_symbols_test.cmake")

# Every source file is UTF-8 (compiled with /utf-8; doa_core switches C4828 off for rcc's Latin-1 path comments).
add_test(NAME source_encoding
    COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check-utf8.ps1"
            "${CMAKE_CURRENT_SOURCE_DIR}/plugins" "${CMAKE_CURRENT_SOURCE_DIR}/common")

add_test(NAME license_notices
    COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check-license.ps1")

# --- Official TeamSpeak 3 Plugin SDK (API 26) ------------------------------
set(TS3_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ts3client-pluginsdk")
add_library(ts3_pluginsdk INTERFACE)
add_library(ts3::pluginsdk ALIAS ts3_pluginsdk)
target_include_directories(ts3_pluginsdk INTERFACE
    "${TS3_SDK_DIR}/include"
    "${TS3_SDK_DIR}/src")   # plugin.h (export declarations) is here

# --- Shared helper code -----------------------------------------------------
add_subdirectory(common)

# --- Plugins: every folder with a plugins/<name>/CMakeLists.txt ------------
file(GLOB _plugin_dirs LIST_DIRECTORIES true "${CMAKE_CURRENT_SOURCE_DIR}/plugins/*")
foreach(_dir IN LISTS _plugin_dirs)
    if(IS_DIRECTORY "${_dir}" AND EXISTS "${_dir}/CMakeLists.txt")
        add_subdirectory("${_dir}")
    endif()
endforeach()

if(TS3_BUILD_SDK_SAMPLE)
    add_ts3_plugin(sdk_test_plugin
        LANGUAGE C
        SOURCES "${TS3_SDK_DIR}/src/plugin.c")
endif()
