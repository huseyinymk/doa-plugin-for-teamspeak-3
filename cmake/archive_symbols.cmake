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
# cmake -DDLL=... -DPDB=... -DDEST_ROOT=... -DVERSION=... -P archive_symbols.cmake
# Keeps a copy of every build's DLL+PDB; TeamSpeak crash dumps are resolved with these symbols. Visual Studio runs this
# also when nothing was linked: a DLL equal to the newest one of its version is not kept again.
get_filename_component(_dll "${DLL}" NAME)
file(GLOB _same LIST_DIRECTORIES true "${DEST_ROOT}/${VERSION}-*")
list(SORT _same ORDER DESCENDING)  # one version: the names differ in the time only
if(_same)
    list(GET _same 0 _newest)
    if(EXISTS "${_newest}/${_dll}")
        file(SHA256 "${_newest}/${_dll}" _old_hash)
        file(SHA256 "${DLL}" _new_hash)
        if(_old_hash STREQUAL _new_hash)
            return()
        endif()
    endif()
endif()

string(TIMESTAMP stamp "%Y%m%d%H%M%S" UTC)
set(dest "${DEST_ROOT}/${VERSION}-${stamp}")
file(MAKE_DIRECTORY "${dest}")
file(COPY "${DLL}" DESTINATION "${dest}")
if(EXISTS "${PDB}")
    file(COPY "${PDB}" DESTINATION "${dest}")
endif()

# Keep only the newest 40 archived builds. Folder names are "<version>-<UTC timestamp>": they are ordered by the
# version's numbers (0.10 after 0.9), then by the time, never as plain text. Folders of another form are left alone:
# "release-<version>-<time>" holds what was packaged (VERSION=release-<version>), for crash reports of published versions.
function(_archive_sort_key name out)
    set(${out} "" PARENT_SCOPE)
    if(NOT name MATCHES "^([0-9]+(\\.[0-9]+)*)-([0-9]+)$")
        return()
    endif()
    set(ts "${CMAKE_MATCH_3}")
    string(REPLACE "." ";" parts "${CMAKE_MATCH_1}")
    list(LENGTH parts n)
    set(key "")
    foreach(i RANGE 0 4)
        set(p 0)
        if(i LESS n)
            list(GET parts ${i} p)
        endif()
        string(LENGTH "${p}" len)
        if(len LESS 9)
            math(EXPR pad "9 - ${len}")
            string(REPEAT "0" ${pad} zeros)
            set(p "${zeros}${p}")
        endif()
        string(APPEND key "${p}.")
    endforeach()
    string(LENGTH "${ts}" len)
    if(len LESS 20)
        math(EXPR pad "20 - ${len}")
        string(REPEAT "0" ${pad} zeros)
        set(ts "${zeros}${ts}")
    endif()
    set(${out} "${key}${ts}" PARENT_SCOPE)
endfunction()

file(GLOB _all LIST_DIRECTORIES true "${DEST_ROOT}/*")
set(_keyed "")
foreach(_d IN LISTS _all)
    if(IS_DIRECTORY "${_d}")
        get_filename_component(_name "${_d}" NAME)
        _archive_sort_key("${_name}" _key)
        if(_key)
            list(APPEND _keyed "${_key}|${_d}")
        endif()
    endif()
endforeach()
list(SORT _keyed ORDER DESCENDING)
list(LENGTH _keyed _n)
if(_n GREATER 40)
    list(SUBLIST _keyed 40 -1 _old)
    foreach(_item IN LISTS _old)
        string(REGEX REPLACE "^[^|]*\\|" "" _d "${_item}")
        file(REMOVE_RECURSE "${_d}")
    endforeach()
endif()
