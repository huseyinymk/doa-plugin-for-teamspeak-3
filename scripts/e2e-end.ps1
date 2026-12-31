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
  DEV ONLY: ends an end-to-end session: TeamSpeak quits, doa_testkit is removed from it, the test server stops.
.DESCRIPTION
  Until then TeamSpeak runs with DOA's test data (.local\e2e-data), not with the user's own.
#>
[CmdletBinding()]
param([switch] $Force)  # close TeamSpeak even if it cannot be seen whether it is connected to a real server
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
if ((Stop-TS3Client -Force:$Force) -and (Close-TS3ErrorReports)) { Write-Host 'TeamSpeak crashed while closing (see above).' -ForegroundColor Red }
foreach ($path in (Join-Path (Get-TS3PluginDir) 'doa_testkit_win64.dll'), (Join-Path $env:APPDATA 'TS3Client\doa-testkit')) {
    if (Test-Path $path) { Remove-Item $path -Recurse -Force; "removed: $path" }
}
"test server: $(& pwsh -NoProfile -File (Join-Path $PSScriptRoot 'testserver.ps1') stop)"
if ($LASTEXITCODE) { throw 'The test server could not be stopped.' }
