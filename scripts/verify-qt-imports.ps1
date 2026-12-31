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
  Checks that every Qt symbol a plugin DLL imports is exported by TeamSpeak's own Qt DLLs.
  If a symbol is missing, TeamSpeak cannot load the plugin ("procedure not found").
  Needs an installed TeamSpeak; a build server (environment variable CI) goes on without the check.
.EXAMPLE
  .\scripts\verify-qt-imports.ps1 -Dll build\bin\Release\doa_plugin_win64.dll
#>
[CmdletBinding()]
param([Parameter(Mandatory)] [string] $Dll)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$tsExe = Get-TS3ClientExe
if (-not $tsExe) {
    if (-not $env:CI) { throw 'TeamSpeak 3 client not found' }
    Write-Host 'SKIPPED: no TeamSpeak on this build server, the Qt imports are not checked' -ForegroundColor Yellow  # (GitHub sets CI)
    return
}
$tsDir = Split-Path $tsExe

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$dumpbin = Get-ChildItem (Join-Path $vs 'VC\Tools\MSVC') -Directory | Sort-Object { [version]$_.Name } -Descending |
    ForEach-Object { Join-Path $_.FullName 'bin\Hostx64\x64\dumpbin.exe' } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $dumpbin) { throw 'dumpbin.exe not found' }

# Parse "dumpbin /imports": blocks start with "    <name>.dll", symbols are lines with hint + name.
$imports = @{}
$current = $null
$importLines = & $dumpbin /nologo /imports $Dll
if ($LASTEXITCODE) { throw "dumpbin /imports failed ($LASTEXITCODE) for $Dll" }
foreach ($line in $importLines) {
    if ($line -match '^\s{4}(\S+\.dll)\s*$') { $current = $Matches[1]; continue }
    if ($current -like 'Qt5*.dll' -and $line -match '^\s+[0-9A-F]+\s+(\S+)\s*$') {
        if (-not $imports.ContainsKey($current)) { $imports[$current] = New-Object System.Collections.Generic.List[string] }
        $imports[$current].Add($Matches[1])
    }
}

$missingTotal = 0
foreach ($qtDll in $imports.Keys | Sort-Object) {
    $path = Join-Path $tsDir $qtDll
    if (-not (Test-Path $path)) {
        Write-Host "MISSING DLL in TeamSpeak: $qtDll" -ForegroundColor Red
        $missingTotal += $imports[$qtDll].Count
        continue
    }
    $exports = New-Object System.Collections.Generic.HashSet[string]
    foreach ($line in (& $dumpbin /nologo /exports $path)) {
        if ($line -match '^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(\S+)') { [void]$exports.Add($Matches[1]) }
    }
    $missing = $imports[$qtDll] | Where-Object { -not $exports.Contains($_) }
    Write-Host ("{0}: {1} imports, {2} missing" -f $qtDll, $imports[$qtDll].Count, @($missing).Count)
    foreach ($m in $missing) { Write-Host "   missing: $m" -ForegroundColor Red }
    $missingTotal += @($missing).Count
}
# this check runs for Qt targets only: no Qt import at all means the parse failed
if ($imports.Count -eq 0) { Write-Host "FAIL: no Qt imports found in $Dll (dumpbin output not understood?)" -ForegroundColor Red; exit 1 }
if ($missingTotal -gt 0) { Write-Host "FAIL: $missingTotal Qt symbols not exported by TeamSpeak" -ForegroundColor Red; exit 1 }
Write-Host 'OK: all Qt imports resolved by TeamSpeak Qt DLLs' -ForegroundColor Green
