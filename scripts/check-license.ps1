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
  Fails when a file of ours does not carry the complete license notice (the one at the top of CMakeLists.txt).
.DESCRIPTION
  Looks at every file of this project (those that git ignores are not) whose format allows comments. third_party is not ours; .gitignore and
  cmake/package.ini.in (it becomes the package.ini that TeamSpeak reads) stay without a notice.
.EXAMPLE
  .\scripts\check-license.ps1
#>
param([string] $Root = (Split-Path $PSScriptRoot))
$ErrorActionPreference = 'Stop'
# the words alone: every language has its own comment marks and line breaks
function Get-Words([string] $text) { ($text -replace '[^\p{L}\p{N}.,:;()<>@/''-]+', ' ' -replace ' (//|/|--|-)(?= )', '').Trim() }
$notice = Get-Words ((Get-Content (Join-Path $Root 'CMakeLists.txt') -TotalCount 18) -join "`n")
if ($notice -notmatch 'SPDX-License-Identifier: GPL-3\.0-only$') { throw 'CMakeLists.txt does not begin with the license notice' }
$types = '.cpp', '.h', '.cmake', '.txt', '.ps1', '.in', '.rc', '.qss', '.css', '.svg', '.qrc', '.yml'
$folders = 'plugins', 'common', 'cmake', 'scripts', 'docs', '.github'
# files that git ignores are not part of the project; a copy without git has only the project's files
$names = & git -C $Root -c core.quotepath=off ls-files --cached --others --exclude-standard 2>$null
if ($LASTEXITCODE) { $names = Get-ChildItem $Root -Recurse -File -Force -Name }
$files = @($names | ForEach-Object { $_.Replace('\', '/') } | Where-Object { $_ -notmatch '/' -or $_.Split('/')[0] -in $folders } |
    ForEach-Object { Join-Path $Root $_ } | Where-Object { Test-Path -LiteralPath $_ } | Get-Item -Force |
    Where-Object { $_.Extension -in $types -and $_.Name -ne 'package.ini.in' })
$bad = @($files | Where-Object { -not (Get-Words ((Get-Content $_.FullName -TotalCount 60) -join "`n")).Contains($notice) })
$bad | ForEach-Object { Write-Host "no complete license notice: $([IO.Path]::GetRelativePath($Root, $_.FullName))" }
if ($bad) { exit 1 }
"$($files.Count) files carry the license notice"
