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
  DEV ONLY: runs ServerQuery commands against the local test server (127.0.0.1:10011) as serveradmin.
.DESCRIPTION
  Exit code 0 when every command answered "error id=0"; 1 when one did not (the answers are still printed) or the
  login failed, the server is not reachable or did not answer in -TimeoutSec.
.EXAMPLE
  .\scripts\tsquery.ps1 "clientlist -uid -groups" "clientedit clid=5 client_is_talker=1"
#>
[CmdletBinding(PositionalBinding = $false)]
param(
    [Parameter(Mandatory, Position = 0, ValueFromRemainingArguments)] [string[]] $Commands,
    # named only: every positional argument is a command
    [int] $TimeoutSec = 10,
    [int] $Port = 10011,     # the script's own test uses a fake server
    [string] $PasswordFile   # default: .local\test-server\serveradmin.txt
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
$pwFile = if ($PasswordFile) { $PasswordFile } else { Join-Path $RepoRoot '.local\test-server\serveradmin.txt' }
if (-not (Test-Path $pwFile)) { throw "No serveradmin password file: $pwFile" }
$pw = (Get-Content $pwFile -Raw).Trim()  # no line break: it would be an extra empty command

$client = New-Object System.Net.Sockets.TcpClient
$failed = 0
try {
    if (-not $client.ConnectAsync('127.0.0.1', $Port).Wait($TimeoutSec * 1000)) {
        throw "ServerQuery 127.0.0.1:$Port did not accept a connection in $TimeoutSec s"
    }
    $client.ReceiveTimeout = $TimeoutSec * 1000  # a read that waits longer throws instead of hanging
    $client.SendTimeout = $TimeoutSec * 1000
    $stream = $client.GetStream()
    $reader = New-Object System.IO.StreamReader($stream, [Text.Encoding]::UTF8)
    $writer = New-Object System.IO.StreamWriter($stream, (New-Object System.Text.UTF8Encoding($false)))
    $writer.NewLine = "`n"
    $writer.AutoFlush = $true
    $null = $reader.ReadLine(); $null = $reader.ReadLine()  # banner

    # the answer lines of one command, up to and including its "error id=… msg=…" line
    function Send-Query([string]$cmd) {
        $writer.WriteLine($cmd)
        $lines = @()
        while ($true) {
            $l = $reader.ReadLine()
            if ($null -eq $l) { throw "ServerQuery closed the connection (after: $($cmd.Split(' ')[0]))" }
            $lines += $l
            if ($l -like 'error id=*') { break }
        }
        $lines
    }
    function Test-QueryOk([string[]]$lines) { $lines.Count -and $lines[-1] -match '^error id=0( |$)' }

    $r = @(Send-Query "login serveradmin $(ConvertTo-QueryValue $pw)")
    if (-not (Test-QueryOk $r)) { throw "ServerQuery login failed: $($r[-1])" }
    $r = @(Send-Query 'use sid=1')
    if (-not (Test-QueryOk $r)) { throw "ServerQuery 'use sid=1' failed: $($r[-1])" }
    foreach ($c in $Commands) {
        "> $c"
        $r = @(Send-Query $c)
        $r
        if (-not (Test-QueryOk $r)) { $failed++ }
    }
    try { $writer.WriteLine('quit') } catch { }
} finally {
    $client.Dispose()
}
if ($failed) { exit 1 }
