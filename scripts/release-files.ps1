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
  Puts together what a release on GitHub offers, in build\release: the package and notes.md, the text of the release.
.DESCRIPTION
  For the build on GitHub (.github/workflows/build.yml), after "build.ps1 -Package". The tag has to name the version that
  was built, and CHANGELOG.md needs a section about it: that section becomes the text of the release.
.EXAMPLE
  .\scripts\release-files.ps1 -Tag v1.0.0
#>
param([Parameter(Mandatory)] [string] $Tag, [string] $Root = (Split-Path $PSScriptRoot))
$ErrorActionPreference = 'Stop'
$version = [regex]::Match((Get-Content (Join-Path $Root 'plugins/doa_plugin/CMakeLists.txt') -Raw), '(?m)^set\(DOA_VERSION (\S+)\)').Groups[1].Value
if ($Tag -cne "v$version") { throw "The tag $Tag does not name the version in plugins/doa_plugin/CMakeLists.txt, $version." }
# "## [1.0.0] - 2026-12-31" up to the next section or the links at the end of the file
$notes = [regex]::Match((Get-Content (Join-Path $Root 'CHANGELOG.md') -Raw), ('(?ms)^## \[' + [regex]::Escape($version) + '\] - \d{4}-\d\d-\d\d\r?$(.*?)(?=^## |^\[[^\]]+\]: |\z)')).Groups[1].Value.Trim()
if (-not $notes) { throw "CHANGELOG.md has no text about $version." }

$out = Join-Path $Root 'build/release'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
[void](New-Item $out -ItemType Directory)
$package = "doa_plugin-$version.ts3_plugin"
Copy-Item (Join-Path $Root "build/packages/$package") $out
[IO.File]::WriteAllText((Join-Path $out 'notes.md'), @"
$notes

## Install

Download ``$package`` below, close TeamSpeak and double-click the file.

"@.Replace("`r`n", "`n"))
Get-ChildItem $out | ForEach-Object { "$($_.Name) ($($_.Length) bytes)" }
