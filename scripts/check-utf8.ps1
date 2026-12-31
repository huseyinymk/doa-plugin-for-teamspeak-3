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
  Fails when a source file of the given folders is not valid UTF-8 (the compiler runs with /utf-8, and C4828 is
  switched off for doa_core because of rcc's Latin-1 path comments).
.EXAMPLE
  .\scripts\check-utf8.ps1 plugins\doa_plugin\src plugins\doa_plugin\tests
#>
param([Parameter(Mandatory, ValueFromRemainingArguments)] [string[]] $Folders)
$ErrorActionPreference = 'Stop'
$strict = [Text.UTF8Encoding]::new($false, $true)
$bad = @()
foreach ($folder in $Folders) {
    foreach ($f in Get-ChildItem $folder -Recurse -File -Include *.cpp, *.h, *.hpp, *.qss, *.tpl, *.json) {
        try { [void]$strict.GetString([IO.File]::ReadAllBytes($f.FullName)) } catch { $bad += $f.FullName }
    }
}
if ($bad) {
    $bad | ForEach-Object { Write-Host "not UTF-8: $_" }
    exit 1
}
'all source files are UTF-8'
