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
# Small helper library shared by all C++ plugins (linked statically into each DLL).
add_library(ts3_common STATIC
    src/ts3.cpp)
add_library(ts3::common ALIAS ts3_common)

target_include_directories(ts3_common PUBLIC include)
target_link_libraries(ts3_common PUBLIC ts3::pluginsdk)
target_compile_features(ts3_common PUBLIC cxx_std_20)
set_target_properties(ts3_common PROPERTIES FOLDER "common")

if(MSVC)
    target_compile_options(ts3_common PRIVATE /W4)
endif()
