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
  DEV ONLY: a real left-button mouse drag between two screen points (testkit "treepos" gives them).
  Refuses unless both points are on a TeamSpeak window; the cursor is put back afterwards.
.EXAMPLE
  .\scripts\mousedrag.ps1 1009 348 984 528
#>
param([int] $X1, [int] $Y1, [int] $X2, [int] $Y2)
# DEV ONLY: a real left-button drag from (X1,Y1) to (X2,Y2), only if both points are on a TeamSpeak window.
$ErrorActionPreference = 'Stop'
Add-Type -Namespace W -Name U -MemberDefinition @"
[DllImport("user32.dll")] public static extern bool SetProcessDpiAwarenessContext(System.IntPtr v);
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, System.UIntPtr e);
[DllImport("user32.dll")] public static extern System.IntPtr WindowFromPoint(POINT p);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(System.IntPtr h, out uint pid);
public struct POINT { public int X; public int Y; }
"@
[void][W.U]::SetProcessDpiAwarenessContext([IntPtr]-4)
function Owner([int] $x, [int] $y) {
    $p = New-Object W.U+POINT; $p.X = $x; $p.Y = $y
    $h = [W.U]::WindowFromPoint($p); $procId = 0
    [void][W.U]::GetWindowThreadProcessId($h, [ref] $procId)
    (Get-Process -Id $procId -ErrorAction SilentlyContinue).ProcessName
}
$a = Owner $X1 $Y1; $b = Owner $X2 $Y2
if ($a -ne 'ts3client_win64' -or $b -ne 'ts3client_win64') { throw "not on TeamSpeak: start=$a end=$b" }
$orig = New-Object W.U+POINT; [void][W.U]::GetCursorPos([ref] $orig)
[void][W.U]::SetCursorPos($X1, $Y1); Start-Sleep -Milliseconds 150
if ((Owner $X1 $Y1) -ne 'ts3client_win64') { [void][W.U]::SetCursorPos($orig.X, $orig.Y); throw 'TeamSpeak is no longer under the start point' }
$down = $false
try {
    [W.U]::mouse_event(0x2, 0, 0, 0, [UIntPtr]::Zero); $down = $true; Start-Sleep -Milliseconds 150
    for ($i = 1; $i -le 15; $i++) {
        [void][W.U]::SetCursorPos([int]($X1 + ($X2 - $X1) * $i / 15), [int]($Y1 + ($Y2 - $Y1) * $i / 15)); Start-Sleep -Milliseconds 40
    }
    Start-Sleep -Milliseconds 300
} finally {
    # never leave the left button held down on the user's desktop
    if ($down) { [W.U]::mouse_event(0x4, 0, 0, 0, [UIntPtr]::Zero); Start-Sleep -Milliseconds 200 }
    [void][W.U]::SetCursorPos($orig.X, $orig.Y)
}
"dragged ($X1,$Y1) -> ($X2,$Y2)"
