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
# cmake -DSCRIPT=<archive_symbols.cmake> -DWORK=<scratch folder> -P archive_symbols_test.cmake
# The symbol archive keeps the newest 40 builds by version number and time: from 0.10 on, the 0.9 builds are the old
# ones (a plain text sort puts "0.9" above "0.10" and would delete the newest builds instead).
file(REMOVE_RECURSE "${WORK}")
set(root "${WORK}/root")
file(MAKE_DIRECTORY "${root}")
file(WRITE "${WORK}/test.dll" "dll")
foreach(i RANGE 10 39)  # 30 builds of 0.9.x
    file(MAKE_DIRECTORY "${root}/0.9.${i}-202601010000${i}")
endforeach()
foreach(i RANGE 10 24)  # 15 builds of 0.10.x, newer
    file(MAKE_DIRECTORY "${root}/0.10.${i}-202602010000${i}")
endforeach()
file(MAKE_DIRECTORY "${root}/notes")  # not an archive: never deleted

execute_process(COMMAND "${CMAKE_COMMAND}" -DDLL=${WORK}/test.dll -DPDB=${WORK}/none.pdb -DDEST_ROOT=${root} -DVERSION=0.10.99 -P "${SCRIPT}"
                RESULT_VARIABLE rc)
if(rc)
    message(FATAL_ERROR "archive_symbols.cmake failed: ${rc}")
endif()

set(errors "")
file(GLOB kept LIST_DIRECTORIES true RELATIVE "${root}" "${root}/*")
list(LENGTH kept n)
if(NOT n EQUAL 41)  # 40 archives + "notes"
    list(APPEND errors "expected 41 folders, found ${n}")
endif()
if(NOT EXISTS "${root}/notes")
    list(APPEND errors "a folder that is not an archive was deleted")
endif()
foreach(i RANGE 10 24)
    if(NOT EXISTS "${root}/0.10.${i}-202602010000${i}")
        list(APPEND errors "newer build 0.10.${i} was deleted")
    endif()
endforeach()
foreach(i RANGE 10 15)  # the six oldest go (30 + 15 + 1 new = 46 archives)
    if(EXISTS "${root}/0.9.${i}-202601010000${i}")
        list(APPEND errors "oldest build 0.9.${i} was kept")
    endif()
endforeach()
foreach(i RANGE 16 39)
    if(NOT EXISTS "${root}/0.9.${i}-202601010000${i}")
        list(APPEND errors "build 0.9.${i} was deleted")
    endif()
endforeach()
file(GLOB fresh LIST_DIRECTORIES true "${root}/0.10.99-*")
if(NOT fresh)
    list(APPEND errors "the new build was not archived")
endif()

# the same DLL again (Visual Studio runs the step also when nothing was linked): no second folder; a changed one: a new folder
function(_count out)
    file(GLOB _found LIST_DIRECTORIES true "${root}/${ARGV1}-*")
    list(LENGTH _found _n)
    set(${out} ${_n} PARENT_SCOPE)
endfunction()
foreach(round RANGE 1 2)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)  # the folder names have seconds
    execute_process(COMMAND "${CMAKE_COMMAND}" -DDLL=${WORK}/test.dll -DPDB=${WORK}/none.pdb -DDEST_ROOT=${root} -DVERSION=0.10.99 -P "${SCRIPT}")
endforeach()
_count(n 0.10.99)
if(NOT n EQUAL 1)
    list(APPEND errors "the same DLL was archived ${n} times")
endif()
file(WRITE "${WORK}/test.dll" "another dll")
execute_process(COMMAND "${CMAKE_COMMAND}" -DDLL=${WORK}/test.dll -DPDB=${WORK}/none.pdb -DDEST_ROOT=${root} -DVERSION=0.10.99 -P "${SCRIPT}")
_count(n 0.10.99)
if(NOT n EQUAL 2)
    list(APPEND errors "a changed DLL was not archived")
endif()

# what was packaged is kept for good (crash reports of a published version can come much later)
file(READ "${CMAKE_CURRENT_LIST_DIR}/../TS3Plugin.cmake" plugin_cmake)
if(NOT plugin_cmake MATCHES "-DVERSION=release-")
    list(APPEND errors "the package target does not archive as release-<version>")
endif()
execute_process(COMMAND "${CMAKE_COMMAND}" -DDLL=${WORK}/test.dll -DPDB=${WORK}/none.pdb -DDEST_ROOT=${root} -DVERSION=release-0.9.0 -P "${SCRIPT}")
foreach(i RANGE 10 54)
    file(MAKE_DIRECTORY "${root}/0.11.${i}-202603010000${i}")
endforeach()
file(WRITE "${WORK}/test.dll" "a third dll")
execute_process(COMMAND "${CMAKE_COMMAND}" -DDLL=${WORK}/test.dll -DPDB=${WORK}/none.pdb -DDEST_ROOT=${root} -DVERSION=0.11.99 -P "${SCRIPT}")
_count(n release-0.9.0)
if(NOT n EQUAL 1)
    list(APPEND errors "the packaged version was deleted")
endif()
file(REMOVE_RECURSE "${WORK}")
if(errors)
    string(REPLACE ";" "\n  " text "${errors}")
    message(FATAL_ERROR "archive_symbols pruning:\n  ${text}")
endif()
message(STATUS "archive_symbols pruning: OK")
