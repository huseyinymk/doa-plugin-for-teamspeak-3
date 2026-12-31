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

# Usage: version_info_test.ps1 -Dll <plugin dll> -Name <name> -Version <x.y.z> -Author <author>
# Windows shows what a plugin file is (Properties > Details): name, version, author and license.
param([string] $Dll, [string] $Name, [string] $Version, [string] $Author)
$v = (Get-Item -LiteralPath $Dll).VersionInfo
$bad = @(
    if ($v.ProductName -cne $Name) { "ProductName '$($v.ProductName)'" }
    if ($v.ProductVersion -cne $Version -or $v.FileVersion -cne $Version) { "version '$($v.ProductVersion)', '$($v.FileVersion)'" }
    if ("$($v.FileVersionRaw)" -ne "$Version.0" -or "$($v.ProductVersionRaw)" -ne "$Version.0") { "version number $($v.FileVersionRaw), $($v.ProductVersionRaw)" }
    if ($v.CompanyName -cne $Author) { "CompanyName '$($v.CompanyName)'" }
    if ($v.LegalCopyright -notmatch "^Copyright \(C\) 20\d\d.* $([regex]::Escape($Author))\. License: GPL-3\.0-only$") { "LegalCopyright '$($v.LegalCopyright)'" }
    if ($v.OriginalFilename -ne (Split-Path $Dll -Leaf)) { "OriginalFilename '$($v.OriginalFilename)'" }
)
$bad | ForEach-Object { Write-Host "$(Split-Path $Dll -Leaf): $_" }
exit $bad.Count
