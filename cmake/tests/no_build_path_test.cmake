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

# Usage: cmake -DDLL=<plugin dll> -DROOT=<source folder> -P no_build_path_test.cmake
# A DLL that is given to others must not tell where it was built (the linker writes the full path of the PDB into it,
# with the name of the Windows user).

cmake_policy(VERSION 3.22)
get_filename_component(_name "${DLL}" NAME_WE)
file(STRINGS "${DLL}" _pdb REGEX "^${_name}\\.pdb$")  # exactly this name: a debugger looks for the PDB under it
if(NOT _pdb)
    message(FATAL_ERROR "${DLL} does not name its PDB as ${_name}.pdb")
endif()
file(STRINGS "${DLL}" _text)
string(TOLOWER "${_text}" _text)
file(TO_CMAKE_PATH "${ROOT}" _root)
string(REPLACE "/" "\\" _native "${_root}")
foreach(_path "${_root}" "${_native}")
    string(TOLOWER "${_path}" _path)
    string(FIND "${_text}" "${_path}" _at)
    if(NOT _at EQUAL -1)
        message(FATAL_ERROR "${DLL} contains the folder it was built in: ${_path}")
    endif()
endforeach()
