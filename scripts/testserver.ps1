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
  Local TeamSpeak 3 test server (.local/test-server), bound to 127.0.0.1 only.
.EXAMPLE
  .\scripts\testserver.ps1 start
  .\scripts\testserver.ps1 status
  .\scripts\testserver.ps1 stop
#>
[CmdletBinding()]
param([Parameter(Mandatory)] [ValidateSet('start', 'stop', 'status')] [string] $Action)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$dir = Join-Path $RepoRoot '.local\test-server'
$exe = Join-Path $dir 'ts3server.exe'
$proc = Get-Process ts3server -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }

switch ($Action) {
    'status' {
        if ($proc) { "running (pid $($proc.Id)) on 127.0.0.1:9987" } else { 'stopped' }
    }
    'stop' {
        if ($proc) { $proc | Stop-Process -Force; 'stopped' } else { 'not running' }
    }
    'start' {
        if (-not (Test-Path $exe)) { throw "Test server not found at $dir" }
        if ($proc) { "already running (pid $($proc.Id))"; break }
        $extra = @()
        $pwFile = Join-Path $dir 'serveradmin.txt'
        # trimmed: a trailing line break would become part of the password
        if (Test-Path $pwFile) { $extra += "serveradmin_password=$((Get-Content $pwFile -Raw).Trim())" }
        Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -ArgumentList ($extra + @(
            'license_accepted=1', 'voice_ip=127.0.0.1', 'query_ip=127.0.0.1', 'filetransfer_ip=127.0.0.1', 'query_protocols=raw'))
        $running = { Get-Process ts3server -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe } | Select-Object -First 1 }
        # ready = ServerQuery listens (tsquery.ps1 right after a first start would otherwise be refused)
        if (-not (Wait-TcpListener -Port 10011 -TimeoutSec 30 -Alive { [bool](& $running) })) {
            if (-not (& $running)) { throw 'Test server did not start; see .local\test-server\logs' }
            throw 'Test server runs but ServerQuery (127.0.0.1:10011) does not listen after 30 s; see .local\test-server\logs'
        }
        "started (pid $((& $running).Id))"
    }
}
