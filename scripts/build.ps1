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
  Builds the plugins (runs the CMake configuration first if needed).
.EXAMPLE
  .\scripts\build.ps1                       # all plugins, Release
  .\scripts\build.ps1 -Plugin hello_world   # one plugin
  .\scripts\build.ps1 -Config Debug
  .\scripts\build.ps1 -Package              # also create the .ts3_plugin packages
  .\scripts\build.ps1 -Clean                # delete the build folder and start over
#>
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')] [string] $Config = 'Release',
    [string] $Plugin,
    [switch] $Package,
    [switch] $Clean,
    [switch] $Test       # run ctest after building
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')

$cmake = Get-CMakeExe
$build = Join-Path $RepoRoot 'build'

function Invoke-CMake([string[]] $cmakeArgs) {
    & $cmake @cmakeArgs
    if ($LASTEXITCODE) { throw "cmake $($cmakeArgs -join ' ') failed ($LASTEXITCODE)" }
}

Push-Location $RepoRoot
try {
    if ($Clean -and (Test-Path $build)) { Remove-Item -Recurse -Force $build }

    Invoke-CMake @('--preset', 'vs2022-x64', '--log-level=WARNING')

    $common = @('--build', $build, '--config', $Config, '--parallel')
    $msbuild = @('--', '/nologo', '/v:minimal')
    if ($Plugin) {
        Invoke-CMake ($common + @('--target', $Plugin) + $msbuild)
        if ($Package) { Invoke-CMake ($common + @('--target', "${Plugin}_package") + $msbuild) }
    } else {
        Invoke-CMake ($common + $msbuild)
        if ($Package) { Invoke-CMake ($common + @('--target', 'ts3_package_all') + $msbuild) }
    }
    if ($Test) {
        if ($Plugin) {  # never run a stale test binary
            foreach ($t in 'doa_tests', 'doa_testkit_tests') { if ($t -ne $Plugin) { Invoke-CMake ($common + @('--target', $t) + $msbuild) } }
        }
        $ctest = Join-Path (Split-Path $cmake) 'ctest.exe'
        & $ctest --test-dir $build -C $Config --output-on-failure --parallel 4
        if ($LASTEXITCODE) { throw "Tests failed ($LASTEXITCODE)" }
    }
} finally {
    Pop-Location
}

$bin = Join-Path $build "bin\$Config"
Write-Host "`nOutput: $bin" -ForegroundColor Green
Get-ChildItem $bin -Filter '*_win*.dll' -ErrorAction SilentlyContinue | ForEach-Object { Write-Host "  $($_.Name)" }
if ($Package) { Write-Host "Packages: $(Join-Path $build 'packages')" -ForegroundColor Green }
