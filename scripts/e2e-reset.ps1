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
  DEV ONLY: fresh end-to-end session — test server up, doa_testkit + doa_plugin deployed, TeamSpeak restarted,
  leftover clients kicked, bans deleted, DOA's test data emptied, tester + bots connected, standard channels created.
.DESCRIPTION
  TeamSpeak is closed cleanly (doa_testkit's "quit", i.e. TeamSpeak's own Quit, so ts3plugin_shutdown runs; a crash
  while closing is reported). It is refused while TeamSpeak is connected to a real server or that cannot be seen (no
  testkit, or it does not answer), and a TeamSpeak that does not close is not killed, unless -Force.

  What it needs, once:
   - a TeamSpeak 3 server in .local\test-server (ts3server.exe, from teamspeak.com); testserver.ps1 starts it on
     127.0.0.1 only. The password of its serveradmin goes into .local\test-server\serveradmin.txt.
   - three identities named "DOA Test Bot 1", "DOA Test Bot 2" and "DOA Test Bot 3" in TeamSpeak (Tools > Identities).
     TeamSpeak uses its default identity, your own, for a bot whose identity does not exist.
   - DOA Plugin and DOA-Testkit enabled in Tools > Options > Addons > Plugins.
  Afterwards: e2e-end.ps1.
.EXAMPLE
  .\scripts\e2e-reset.ps1 -Bots 3
  .\scripts\e2e-reset.ps1 -Force      # kill TeamSpeak if it does not close (e.g. minimised to the tray, no testkit)
#>
[CmdletBinding()]
param([ValidateRange(0, 3)] [int] $Bots = 3, [switch] $NoBuild, [switch] $Force)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
Push-Location $RepoRoot
try {
    & pwsh -NoProfile -File scripts/testserver.ps1 start | Out-Host
    if ($LASTEXITCODE) { throw 'test server did not start' }
    Clear-TestServerBans
    # tests connect four clients from one address again and again: the default limits ban that address for a while
    & pwsh -NoProfile -File scripts/tsquery.ps1 'serveredit virtualserver_antiflood_points_tick_reduce=1000 virtualserver_antiflood_points_needed_command_block=100000 virtualserver_antiflood_points_needed_ip_block=100000' | Out-Null
    if ($LASTEXITCODE) { throw 'the test server''s flood limits could not be raised' }
    if (-not $NoBuild) { Invoke-DevScript 'build.ps1' -Failed 'build failed (see above)' }
    $exe = Get-TS3ClientExe
    if (-not $exe) { throw 'TeamSpeak 3 client not found' }
    # close TeamSpeak so both DLLs can be replaced, then start it again
    if (Stop-TS3Client -Force:$Force) {
        if (Close-TS3ErrorReports) { Write-Host 'TeamSpeak crashed while closing (see above).' -ForegroundColor Red }
    }
    foreach ($p in 'doa_testkit', 'doa_plugin') {
        Invoke-DevScript 'deploy.ps1' @('-Plugin', $p) -Failed "deploy $p failed (see above)"
    }
    # a fresh DOA data folder of its own: no settings left over from earlier tests, and never the user's data
    if (Test-Path $E2EDataDir) { Remove-Item $E2EDataDir -Recurse -Force }
    # the tests look for the English texts, whatever the language of Windows is, and ask nothing on the internet
    New-Item -ItemType Directory -Force $E2EDataDir | Out-Null
    Set-Content (Join-Path $E2EDataDir 'global.json') '{"general": {"language": "en", "updateCheck": false}}' -Encoding utf8NoBOM
    $started = Get-Date
    Start-TS3Client -E2E
    $list = & pwsh -NoProfile -File scripts/tsquery.ps1 'clientlist'
    if ($LASTEXITCODE) { throw "tsquery clientlist failed: $($list -join ' ')" }
    $ids = [regex]::Matches(($list -join "`n"), 'clid=(\d+) cid=\d+ client_database_id=\d+ client_nickname=\S+ client_type=0') | ForEach-Object { $_.Groups[1].Value }
    if ($ids) {
        $kick = & pwsh -NoProfile -File scripts/tsquery.ps1 ('clientkick reasonid=5 reasonmsg=reset ' + (($ids | ForEach-Object { "clid=$_" }) -join '|'))
        if ($LASTEXITCODE) { throw "tsquery clientkick failed: $($kick -join ' ')" }
    }
    $out = Join-Path $env:APPDATA 'TS3Client\doa-testkit\out.log'
    # READY of this start (the testkit deletes out.log when it starts, so an older READY does not count)
    $fresh = { (Test-Path $out) -and (Get-Item $out).LastWriteTime -gt $started -and (Select-String -Path $out -Pattern ' READY' -Quiet) }
    for ($i = 0; $i -lt 40 -and -not (& $fresh); $i++) { Start-Sleep 1 }
    if (-not (& $fresh)) { throw 'doa_testkit did not start in 40 s (is it enabled in TeamSpeak?)' }
    Start-Sleep 3
    $up = $false
    for ($try = 0; $try -lt 3 -and -not $up; $try++) {
        $r = & pwsh -NoProfile -File scripts/e2e.ps1 "up $Bots" -TimeoutSec 60
        if ($LASTEXITCODE -eq 0) { $r; $up = $true } else { Write-Host "up: $r" -ForegroundColor Yellow }
    }
    if (-not $up) { throw "e2e: tester/bots did not come up: $r" }
    foreach ($c in 'Room', 'RoomB') {
        $r = & pwsh -NoProfile -File scripts/e2e.ps1 "mkchannel $c"
        if ($LASTEXITCODE) { throw "mkchannel ${c}: $r" }
    }
    if (Close-TS3ErrorReports -WaitSeconds 0) { throw 'TeamSpeak crashed during the reset' }
    'e2e session ready'
} finally { Pop-Location }
