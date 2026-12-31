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
  Sends one command to the DOA test kit plugin (running inside TeamSpeak) and waits for its answer.
.DESCRIPTION
  Exit code: 0 = OK, 1 = FAIL, 2 = no answer in time (or the test kit is not running).
  "events" prints the EVENT lines of the test kit's own connections (POKE, TEXT, MOVED, KICKED_*, BANNED,
  DISCONNECTED, SERVER_ERROR = what the server refused, e.g. a banned bot). By default only those since the test kit received the last command; with -Since N those of the
  last N seconds. Exit code 0 if there is at least one, 1 if there is none, 2 if the test kit has no log.
.EXAMPLE
  .\scripts\e2e.ps1 "up 3"
  .\scripts\e2e.ps1 "ctxmenu channel Default Channel | Poke All Clients in Channel…"
  .\scripts\e2e.ps1 "dialog doa_settings ctxtexts page_general/<child>"   # the texts of that child's context menu
  .\scripts\e2e.ps1 "quit"                  # TeamSpeak's own Quit ("quit force": also with a real server connected)
  .\scripts\e2e.ps1 "events"                # EVENT lines since the last command
  .\scripts\e2e.ps1 "events" -Since 120     # EVENT lines of the last 120 seconds
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position = 0)] [string] $Command,
    [int] $TimeoutSec = 30,
    [int] $Since = 60
)
$ErrorActionPreference = 'Stop'
$dir = Join-Path $env:APPDATA 'TS3Client\doa-testkit'
$out = Join-Path $dir 'out.log'
if (-not (Test-Path $dir)) {
    "Test kit not running (no $dir). Deploy doa_testkit and start TeamSpeak."
    exit 2
}

# The complete lines of out.log from byte $From on, and the position after them. Shared read: the test kit appends
# while we read. A log shorter than $From was started anew (TeamSpeak restarted): it is read from the start.
function Read-OutLog([long]$From) {
    $fs = [IO.File]::Open($out, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]'ReadWrite, Delete')
    try {
        if ($fs.Length -lt $From) { $From = 0 }
        $buf = New-Object byte[] ([int]($fs.Length - $From))
        [void]$fs.Seek($From, [IO.SeekOrigin]::Begin)
        $n = 0
        while ($n -lt $buf.Length) {
            $r = $fs.Read($buf, $n, $buf.Length - $n)
            if ($r -le 0) { break }
            $n += $r
        }
        $last = if ($n -gt 0) { [Array]::LastIndexOf($buf, [byte]10, $n - 1) } else { -1 }
        if ($last -lt 0) { return @{ Lines = @(); Pos = $From } }
        $text = [Text.Encoding]::UTF8.GetString($buf, 0, $last).TrimEnd("`r")
        return @{ Lines = @($text -split "`r?`n"); Pos = $From + $last + 1 }
    } finally { $fs.Dispose() }
}

# the time stamp of a log line ("yyyy-MM-ddTHH:mm:ss.fff"; older test kits wrote "HH:mm:ss.fff", meaning today)
function Get-Stamp([string]$s) {
    $d = [datetime]::MinValue
    $formats = [string[]]@('yyyy-MM-ddTHH:mm:ss.fff', 'HH:mm:ss.fff')
    if ([datetime]::TryParseExact($s, $formats, [Globalization.CultureInfo]::InvariantCulture, [Globalization.DateTimeStyles]::None, [ref]$d)) { return $d }
    return $null
}

if ($Command.Trim() -eq 'events') {
    if (-not (Test-Path $out)) {
        "No $out (the test kit is not running)."
        exit 2
    }
    $lines = (Read-OutLog 0).Lines
    $lastCmd = -1
    for ($i = $lines.Count - 1; $i -ge 0; $i--) { if ($lines[$i] -match '^\S+ CMD ') { $lastCmd = $i; break } }
    if ($PSBoundParameters.ContainsKey('Since') -or $lastCmd -lt 0) {
        $cut = (Get-Date).AddSeconds(-$Since)
        $events = @($lines | Where-Object { $_ -match '^(\S+) EVENT ' -and (Get-Stamp $Matches[1]) -ge $cut })
    } else {
        $events = @($lines | Select-Object -Skip ($lastCmd + 1) | Where-Object { $_ -match '^\S+ EVENT ' })
    }
    $events
    if ($events.Count) { exit 0 } else { exit 1 }
}

$id = 'c' + [guid]::NewGuid().ToString('N').Substring(0, 8)
$pos = if (Test-Path $out) { (Get-Item $out).Length } else { 0 }  # the answer comes after this
$utf8 = New-Object System.Text.UTF8Encoding($false)
[IO.File]::AppendAllText((Join-Path $dir 'cmd.txt'), "$id $Command`n", $utf8)

$deadline = (Get-Date).AddSeconds($TimeoutSec)
while ((Get-Date) -lt $deadline) {
    if (Test-Path $out) {
        try {
            $read = Read-OutLog $pos
            $pos = $read.Pos
            $line = $read.Lines | Where-Object { $_ -match " (OK|FAIL) $id( |$)" } | Select-Object -First 1
            if ($line) {
                $line
                if ($line -match " FAIL $id") { exit 1 } else { exit 0 }
            }
        } catch [System.IO.IOException] { }  # the test kit is just recreating the log
    }
    Start-Sleep -Milliseconds 200
}
"TIMEOUT $id $Command"
exit 2
