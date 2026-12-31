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
  Copies a built plugin DLL to the TeamSpeak 3 plugin folder (%APPDATA%\TS3Client\plugins).
.DESCRIPTION
  While TeamSpeak is running, the DLL of a loaded plugin is locked. In that case:
    - disable the plugin in TeamSpeak under Tools > Options > Addons > Plugins and try again, or
    - use -Restart to close TeamSpeak, copy and start it again.
  -Restart closes TeamSpeak cleanly, with its own Quit, through doa_testkit (ts3plugin_shutdown runs). It stops if
  TeamSpeak is connected to a real server, or if that cannot be seen (no testkit, or it does not answer); -Force
  closes it anyway: WM_CLOSE to the window, then Stop-Process if it does not close (minimised to the tray).
  -Restart -E2E: TeamSpeak starts with "--doa-data=<.local\e2e-data>"; DOA does not touch the user's own data.
.EXAMPLE
  .\scripts\deploy.ps1 -Plugin hello_world
  .\scripts\deploy.ps1 -Plugin hello_world -Build -Restart
  .\scripts\deploy.ps1 -Plugin doa_plugin -Restart -E2E
  .\scripts\deploy.ps1 -Plugin doa_plugin -Restart -Force
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Plugin,
    [ValidateSet('Release', 'Debug')] [string] $Config = 'Release',
    [switch] $Build,     # build first
    [switch] $Restart,   # close TeamSpeak -> copy -> start it again
    [switch] $E2E,       # -Restart: start again with DOA data under .local\e2e-data (the user's data stays untouched)
    [switch] $Force,     # -Restart: close despite a real server connection; kill if it does not close
    [string] $PluginDir  # default: %APPDATA%\TS3Client\plugins
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

if ($Build) {
    & (Join-Path $PSScriptRoot 'build.ps1') -Plugin $Plugin -Config $Config
}

if (-not $PluginDir) { $PluginDir = Get-TS3PluginDir }
$dllName = "${Plugin}_win64.dll"
$dll = Join-Path $RepoRoot "build\bin\$Config\$dllName"
if (-not (Test-Path $dll)) { throw "Not found: $dll  (run .\scripts\build.ps1 -Plugin $Plugin first)" }
New-Item -ItemType Directory -Force $PluginDir | Out-Null

$target = Join-Path $PluginDir $dllName
$same = (Test-Path $target) -and (Get-FileHash $target).Hash -eq (Get-FileHash $dll).Hash
if ($same) { Write-Host "Unchanged: $dllName is already up to date, not copied." -ForegroundColor Green }
if ($same -and -not $Restart) { return }

$wasRunning = $false
if ($Restart) {
    $wasRunning = Stop-TS3Client -Force:$Force
}

try {
    if (-not $same) {
        Copy-Item $dll $target -Force
        Write-Host "Copied: $dllName -> $PluginDir" -ForegroundColor Green
    }
} catch [System.IO.IOException] {
    Write-Host "The DLL is locked (TeamSpeak is using the plugin)." -ForegroundColor Yellow
    Write-Host "Disable the plugin in TeamSpeak and try again, or use -Restart." -ForegroundColor Yellow
    throw
} finally {
    # TeamSpeak was closed by this script: it is started again even when the copy failed
    if ($wasRunning) {
        if (Close-TS3ErrorReports) { Write-Host 'TeamSpeak crashed while closing (see above).' -ForegroundColor Red }
        if (Get-TS3ClientExe) {
            Start-TS3Client -E2E:$E2E
            Write-Host "TeamSpeak restarted$(if ($E2E) { ' (with test data)' })."
        } else {
            Write-Host 'TeamSpeak not found: start it yourself.' -ForegroundColor Yellow
        }
    }
}
