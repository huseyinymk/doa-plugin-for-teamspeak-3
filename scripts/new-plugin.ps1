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

#requires -Version 7.0

<#
.SYNOPSIS
  Creates a new plugin folder from the plugins/hello_world template.
.EXAMPLE
  .\scripts\new-plugin.ps1 -Name afk_mover -DisplayName "AFK Mover" -Description "Moves AFK users"
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [ValidatePattern('^[a-z][a-z0-9_]*$')] [string] $Name,
    # written into CMake strings, C string literals and package.ini: no quote, backslash or line break
    [ValidatePattern('^[^"\\\r\n]*$')] [string] $DisplayName = $Name,
    [ValidatePattern('^[^"\\\r\n]*$')] [string] $Description = $DisplayName
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$src = Join-Path $RepoRoot 'plugins\hello_world'
$dst = Join-Path $RepoRoot "plugins\$Name"
if (Test-Path $dst) { throw "Already exists: $dst" }

Copy-Item $src $dst -Recurse

$utf8 = New-Object System.Text.UTF8Encoding($false)
$cmakeFile = Join-Path $dst 'CMakeLists.txt'
$license = [IO.File]::ReadAllText($cmakeFile, $utf8) -replace '(?s)\r?\nadd_ts3_plugin.*'
$cmakeText = @"
$license
add_ts3_plugin($Name
    NAME "$DisplayName"
    VERSION 0.1.0
    DESCRIPTION "$Description"
    SOURCES
        src/main.cpp)
"@
[IO.File]::WriteAllText($cmakeFile, $cmakeText + "`n", $utf8)

$main = Join-Path $dst 'src\main.cpp'
$code = [IO.File]::ReadAllText($main, $utf8)
$code = $code.Replace('// Hello World - TeamSpeak 3 plugin template.', "// $DisplayName - TeamSpeak 3 plugin.")
$code = $code.Replace('return "hello";', "return `"$Name`";").Replace('/hello', "/$Name")
[IO.File]::WriteAllText($main, $code, $utf8)

Write-Host "Created: $dst" -ForegroundColor Green
Write-Host "Build:  .\scripts\build.ps1 -Plugin $Name"
Write-Host "Deploy: .\scripts\deploy.ps1 -Plugin $Name -Restart"
