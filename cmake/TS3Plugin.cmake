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
# add_ts3_plugin(<target>
#     [NAME "Display Name"]          # name shown in TeamSpeak (default: <target>)
#     [VERSION 1.0.0]                # default: 0.1.0
#     [AUTHOR "Author"]              # default: TS3_PLUGIN_DEFAULT_AUTHOR
#     [DESCRIPTION "Description"]
#     [LANGUAGE C|CXX]               # default: CXX (C++ links ts3::common)
#     SOURCES a.cpp b.cpp ...)
#
# Produces:
#   build/bin/<Config>/<target>_win64.dll       -> TeamSpeak plugin
#   <target>_package target                     -> build/packages/<target>-<ver>.ts3_plugin
#   #include "plugin_info.h"                    -> PLUGIN_NAME / VERSION / AUTHOR / DESCRIPTION / API_VERSION
#
# Note: do not use double quotes (") in NAME/AUTHOR/DESCRIPTION.

set(TS3_PLUGIN_API_VERSION 26 CACHE STRING "TeamSpeak plugin API version (3.6.x = 26)")
set(_TS3_PLUGIN_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}")

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(TS3_PLATFORM_SUFFIX "win64")
else()
    set(TS3_PLATFORM_SUFFIX "win32")
endif()

if(NOT TARGET ts3_package_all)
    add_custom_target(ts3_package_all)
endif()

# Qt targets: they run on TeamSpeak's Qt 5.15.2 DLLs. TeamSpeak has no debug Qt, so every
# configuration uses release Qt + /MD and leaves _DEBUG undefined.
function(ts3_apply_qt target)
    find_package(Qt5 5.15 REQUIRED COMPONENTS Core Gui Widgets)
    set_target_properties(${target} PROPERTIES
        MSVC_RUNTIME_LIBRARY "MultiThreadedDLL"
        AUTOMOC ON
        MAP_IMPORTED_CONFIG_DEBUG Release)
    if(MSVC)
        target_compile_options(${target} PRIVATE /U_DEBUG)
    endif()
endfunction()

# Post-build: Qt import check + DLL/PDB archive (.local/symbols/<target>/<version>-<time>/)
function(ts3_qt_post_build target version)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_SOURCE_DIR}/scripts/verify-qt-imports.ps1" -Dll "$<TARGET_FILE:${target}>"
        COMMAND "${CMAKE_COMMAND}" -DDLL=$<TARGET_FILE:${target}> -DPDB=$<TARGET_PDB_FILE:${target}>
                -DDEST_ROOT=${CMAKE_SOURCE_DIR}/.local/symbols/${target} -DVERSION=${version}
                -P "${_TS3_PLUGIN_CMAKE_DIR}/archive_symbols.cmake"
        VERBATIM)
endfunction()

function(add_ts3_plugin target)
    cmake_parse_arguments(ARG "QT;NO_PACKAGE" "NAME;VERSION;AUTHOR;DESCRIPTION;LANGUAGE" "SOURCES" ${ARGN})

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "add_ts3_plugin(${target}): SOURCES is required")
    endif()
    if(NOT ARG_NAME)
        set(ARG_NAME "${target}")
    endif()
    if(NOT ARG_VERSION)
        set(ARG_VERSION "0.1.0")
    endif()
    if(NOT ARG_AUTHOR)
        set(ARG_AUTHOR "${TS3_PLUGIN_DEFAULT_AUTHOR}")
    endif()
    if(NOT ARG_DESCRIPTION)
        set(ARG_DESCRIPTION "${ARG_NAME}")
    endif()
    if(NOT ARG_LANGUAGE)
        set(ARG_LANGUAGE CXX)
    endif()

    set(PLUGIN_NAME "${ARG_NAME}")
    set(PLUGIN_VERSION "${ARG_VERSION}")
    set(PLUGIN_AUTHOR "${ARG_AUTHOR}")
    set(PLUGIN_DESCRIPTION "${ARG_DESCRIPTION}")
    set(PLUGIN_API_VERSION "${TS3_PLUGIN_API_VERSION}")
    set(PLUGIN_PLATFORM "${TS3_PLATFORM_SUFFIX}")

    set(_gen "${CMAKE_CURRENT_BINARY_DIR}/${target}_generated")
    configure_file("${_TS3_PLUGIN_CMAKE_DIR}/plugin_info.h.in" "${_gen}/plugin_info.h" @ONLY)
    configure_file("${_TS3_PLUGIN_CMAKE_DIR}/package.ini.in" "${_gen}/package.ini" @ONLY NEWLINE_STYLE CRLF)

    if(NOT ARG_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
        message(FATAL_ERROR "add_ts3_plugin(${target}): VERSION has to be x.y.z, not ${ARG_VERSION}")
    endif()
    string(REPLACE "." "," _version_numbers "${ARG_VERSION}.0")
    configure_file("${_TS3_PLUGIN_CMAKE_DIR}/version_info.rc.in" "${_gen}/version_info.rc" @ONLY)

    add_library(${target} SHARED ${ARG_SOURCES} "${_gen}/version_info.rc")
    target_include_directories(${target} PRIVATE "${_gen}")
    target_link_libraries(${target} PRIVATE ts3::pluginsdk)
    if(ARG_QT)
        ts3_apply_qt(${target})
        target_link_libraries(${target} PRIVATE Qt5::Widgets)
        ts3_qt_post_build(${target} ${ARG_VERSION})
    elseif(ARG_LANGUAGE STREQUAL "CXX")
        # ts3::common is built with the static CRT (/MT); it is not mixed with Qt (/MD) targets.
        target_link_libraries(${target} PRIVATE ts3::common)
    endif()

    set_target_properties(${target} PROPERTIES
        PREFIX ""
        OUTPUT_NAME "${target}_${TS3_PLATFORM_SUFFIX}"
        FOLDER "plugins")

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        # PDBs for release builds too (to analyze TeamSpeak crash dumps)
        target_compile_options(${target} PRIVATE $<$<CONFIG:Release>:/Zi>)
        target_link_options(${target} PRIVATE $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>)
        # The DLL names its PDB without the folder: the full path would show the Windows user name of whoever built it
        target_link_options(${target} PRIVATE "/PDBALTPATH:$<TARGET_PDB_FILE_NAME:${target}>")
    endif()

    add_test(NAME ${target}_no_build_path
        COMMAND "${CMAKE_COMMAND}" "-DDLL=$<TARGET_FILE:${target}>" "-DROOT=${CMAKE_SOURCE_DIR}"
                -P "${_TS3_PLUGIN_CMAKE_DIR}/tests/no_build_path_test.cmake")
    add_test(NAME ${target}_version_info
        COMMAND pwsh -NoProfile -ExecutionPolicy Bypass -File "${_TS3_PLUGIN_CMAKE_DIR}/tests/version_info_test.ps1"
                -Dll "$<TARGET_FILE:${target}>" -Name "${ARG_NAME}" -Version "${ARG_VERSION}" -Author "${ARG_AUTHOR}")

    # --- .ts3_plugin package (zip: package.ini + plugins/<dll> + plugins/<target>/<license texts>) ---
    # Everybody who gets the program gets its license, too (GPL section 4).
    set(_license "")
    foreach(_f LICENSE DISCLAIMER.md PRIVACY.md TRADEMARKS.md THIRD-PARTY-NOTICES.md)
        list(APPEND _license "${CMAKE_SOURCE_DIR}/${_f}")
    endforeach()
    set(_archive "")
    if(ARG_QT)  # the symbols of a packaged build are never pruned: it may have been published
        set(_archive COMMAND "${CMAKE_COMMAND}" -DDLL=$<TARGET_FILE:${target}> -DPDB=$<TARGET_PDB_FILE:${target}>
            -DDEST_ROOT=${CMAKE_SOURCE_DIR}/.local/symbols/${target} -DVERSION=release-${ARG_VERSION}
            -P "${_TS3_PLUGIN_CMAKE_DIR}/archive_symbols.cmake")
    endif()
    set(_stage "${CMAKE_CURRENT_BINARY_DIR}/${target}_package_stage")
    set(_pkg_dir "${CMAKE_BINARY_DIR}/packages")
    set(_pkg "${_pkg_dir}/${target}-${ARG_VERSION}.ts3_plugin")
    add_custom_target(${target}_package
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${_stage}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_stage}/plugins/${target}" "${_pkg_dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:${target}>" "${_stage}/plugins/"
        COMMAND "${CMAKE_COMMAND}" -E copy ${_license} "${_stage}/plugins/${target}/"
        COMMAND "${CMAKE_COMMAND}" -E copy "${_gen}/package.ini" "${_stage}/package.ini"
        COMMAND "${CMAKE_COMMAND}" -E rm -f "${_pkg}"
        COMMAND "${CMAKE_COMMAND}" -E chdir "${_stage}"
                "${CMAKE_COMMAND}" -E tar cf "${_pkg}" --format=zip package.ini plugins
        ${_archive}
        COMMAND "${CMAKE_COMMAND}" -E echo "Package: ${_pkg}"
        DEPENDS ${target}
        VERBATIM)
    set_target_properties(${target}_package PROPERTIES FOLDER "packages")
    if(NOT ARG_NO_PACKAGE)  # dev-only plugins are never in "package all"
        add_dependencies(ts3_package_all ${target}_package)
    endif()
endfunction()
