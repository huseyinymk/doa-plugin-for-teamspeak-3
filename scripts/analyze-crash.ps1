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
  Analyzes the newest TeamSpeak crash dump with cdb (WinDbg) and the archived symbols of DOA Plugin and doa_testkit.
.DESCRIPTION
  TeamSpeak writes dumps to %APPDATA%\TS3Client\crashdumps. Every build archives its DLL+PDB in
  .local\symbols\<target>\<version>-<timestamp>\ (target: doa_plugin or doa_testkit), so the stack shows their source
  files and line numbers.
  The full cdb output is saved to .local\crash-analysis\<dump>.txt. A dump extracted from a zip holds the memory of
  the crashed session: it is deleted after the analysis unless -KeepDump.
.EXAMPLE
  .\scripts\analyze-crash.ps1
  .\scripts\analyze-crash.ps1 -Dump C:\path\to\file.dmp
#>
[CmdletBinding()]
param(
    [string] $Dump,
    [string] $Commands = '.ecxr; kb 40; !analyze -v; lmvm doa_plugin_win64; lmvm doa_testkit_win64; q',
    [int] $TimeoutSec = 600,  # cdb downloading symbols can hang
    [switch] $KeepDump
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

if (-not $Dump) {
    # TeamSpeak packs dumps as ts3dump_*.zip (with the .dmp inside) when it starts the next time.
    $dumpDir = Join-Path $env:APPDATA 'TS3Client\crashdumps'
    $latest = Get-ChildItem $dumpDir -Recurse -Include *.dmp, *.zip -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $latest) { 'No crash dumps found.'; exit 0 }
    $Dump = $latest.FullName
}
$extract = $null
if ($Dump -like '*.zip') {
    $extract = Join-Path $RepoRoot (".local\crash-analysis\" + [IO.Path]::GetFileNameWithoutExtension($Dump))
    Remove-Item $extract -Recurse -Force -ErrorAction SilentlyContinue  # never analyse a stale extraction
    New-Item -ItemType Directory -Force $extract | Out-Null
    try { Expand-Archive -LiteralPath $Dump -DestinationPath $extract -Force -ErrorAction Stop | Out-Null }  # PS 7.7 prints a loaded assembly
    catch {
        # TeamSpeak's reporter writes the zip's directory only when its "send?" window is answered; when that
        # window was closed (Close-TS3ErrorReports) the entries are still there: read them from the local headers.
        Expand-BrokenZip -Zip $Dump -OutDir $extract
    }
    # The crash's own minidump is the GUID-named one (the ts3_clientui one is the same crash, written by the UI).
    $inner = Get-ChildItem $extract -Recurse -Filter *.dmp | Sort-Object @{ e = { $_.Name -like 'ts3_clientui*' }; Descending = $false }, @{ e = 'Length'; Descending = $true } | Select-Object -First 1
    if (-not $inner) { throw "No .dmp inside $Dump" }
    $Dump = $inner.FullName
}
if (-not (Test-Path $Dump)) { throw "Dump not found: $Dump" }

$pkg = Get-AppxPackage Microsoft.WinDbg -ErrorAction SilentlyContinue
if (-not $pkg) { throw 'WinDbg is not installed. Run: winget install --id Microsoft.WinDbg -e --scope user' }
$cdb = Join-Path $pkg.InstallLocation 'amd64\cdb.exe'

$symDirs = @(Get-SymbolDirs)
$tsExe = Get-TS3ClientExe
$tsDir = if ($tsExe) { @(Split-Path $tsExe) } else { Write-Host 'TeamSpeak not found: its own modules have no symbols/images.' -ForegroundColor Yellow; @() }
$cache = Join-Path $RepoRoot '.local\symcache'
$symPath = (@($symDirs) + $tsDir + @("srv*$cache*https://msdl.microsoft.com/download/symbols")) -join ';'
$imgPath = (@($symDirs) + $tsDir) -join ';'

$outDir = Join-Path $RepoRoot '.local\crash-analysis'
New-Item -ItemType Directory -Force $outDir | Out-Null
$outFile = Join-Path $outDir ([IO.Path]::GetFileNameWithoutExtension($Dump) + '.txt')

"Dump:    $Dump"
"Symbols: $($symDirs.Count) archived builds (DOA Plugin and doa_testkit)"
try {
    $run = Invoke-ProcessWithTimeout -FilePath $cdb -Arguments @('-z', $Dump, '-y', $symPath, '-i', $imgPath, '-c', $Commands) -TimeoutSec $TimeoutSec
    $run.Text | Set-Content $outFile -Encoding utf8
    if ($run.TimedOut) { Write-Host "cdb did not finish in $TimeoutSec s (symbol download?): the report is partial." -ForegroundColor Yellow }
} finally {
    if ($extract -and -not $KeepDump) { Remove-Item $extract -Recurse -Force -ErrorAction SilentlyContinue }
}
"Report:  $outFile"
''
# The summary: what crashed and where, then the top of the stack (DOA Plugin, Qt or TeamSpeak frames alike).
$lines = @(Get-Content $outFile -Encoding utf8)
$lines | Where-Object { $_ -match '^(FAILURE_BUCKET_ID|EXCEPTION_CODE_STR|FAULTING_SOURCE_\w+|MODULE_NAME|IMAGE_NAME|SYMBOL_NAME|PROCESS_NAME):' }
$at = [Array]::FindIndex([string[]]$lines, [Predicate[string]] { param($l) $l -match '^STACK_TEXT:' })
if ($at -ge 0) {
    ''
    'STACK_TEXT (top 25 frames):'
    $lines | Select-Object -Skip ($at + 1) | Where-Object { $_.Trim() } | Select-Object -First 25 |
        ForEach-Object { $_ -replace '^.*\s:\s', '' }  # the call site only (not the stack/argument columns)
} else {
    $lines | Where-Object { $_ -match 'doa_plugin_win64|doa_testkit_win64|Qt5\w+!' } | Select-Object -First 25
}
