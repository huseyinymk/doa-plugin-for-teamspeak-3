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

# Shared helpers (dot-sourced by the other scripts).

$script:RepoRoot = Split-Path -Parent $PSScriptRoot

function Get-CMakeExe {
    $cmd = Get-Command cmake -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (Test-Path $vswhere) {
        $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vs) {
            $exe = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
            if (Test-Path $exe) { return $exe }
        }
    }
    throw 'cmake not found. Visual Studio 2022 Build Tools (C++ + CMake component) must be installed.'
}

# The installed TeamSpeak: Exe, and Config (the registry's ConfigLocation, 0 = its settings are in %APPDATA%\TS3Client).
# A removed installation may still be in the registry: the first one whose program exists counts.
function Get-TS3Install {
    $found = foreach ($key in 'HKCU:\Software\TeamSpeak 3 Client', 'HKLM:\Software\TeamSpeak 3 Client') {
        $values = Get-ItemProperty $key -ErrorAction SilentlyContinue
        if ($values.'(default)') { @{ Dir = $values.'(default)'; Config = $values.ConfigLocation } }
    }
    $usual = @{ Dir = Join-Path $env:LOCALAPPDATA 'Programs\TeamSpeak 3 Client' }, @{ Dir = Join-Path $env:ProgramFiles 'TeamSpeak 3 Client' }
    foreach ($i in @($found) + $usual) {
        if (-not $i) { continue }
        $exe = [IO.Path]::Combine($i.Dir, 'ts3client_win64.exe')  # (Join-Path stops when the drive is gone)
        if (Test-Path $exe) { return @{ Exe = $exe; Config = $i.Config } }
    }
}

function Get-TS3ClientExe { return (Get-TS3Install).Exe }

# TeamSpeak's plugin folder of this user
function Get-TS3PluginDir {
    $config = (Get-TS3Install).Config
    if ($config -and $config -ne '0') { throw "TeamSpeak does not keep its settings in %APPDATA%\TS3Client (ConfigLocation $config in the registry); these scripts expect them there." }
    return Join-Path $env:APPDATA 'TS3Client\plugins'
}

# TeamSpeak's crash reporter (error_report.exe) opens a "send report? yes/no" window after a crash. During
# development runs nothing is sent: the window is closed (process stopped) without answering. Waits a little,
# because the reporter starts a few seconds after the crash. Returns $true if there was one (TeamSpeak crashed).
function Close-TS3ErrorReports([int]$WaitSeconds = 3) {
    for ($i = 0; $i -le $WaitSeconds; $i++) {
        $p = Get-Process error_report -ErrorAction SilentlyContinue
        if ($p) {
            $p | Stop-Process -Force
            Write-Host "Closed TeamSpeak's crash report window (nothing sent). Analyse it: .\scripts\analyze-crash.ps1" -ForegroundColor Yellow
            return $true
        }
        if ($i -lt $WaitSeconds) { Start-Sleep 1 }
    }
    return $false
}

function Wait-TS3ClientExit([int]$TimeoutSec) {
    $end = (Get-Date).AddSeconds($TimeoutSec)
    do {
        if (-not (Get-Process ts3client_win64 -ErrorAction SilentlyContinue)) { return $true }
        Start-Sleep -Milliseconds 250
    } while ((Get-Date) -lt $end)
    return -not (Get-Process ts3client_win64 -ErrorAction SilentlyContinue)
}

# Is doa_testkit loaded in this TeamSpeak? An ordinary shell cannot read the module list of a TeamSpeak that runs as
# administrator (PowerShell gives an empty list): then the testkit's log names its process, and an installed testkit
# counts as loaded, because only it can tell whether TeamSpeak is connected to a real server.
function Test-TestkitLoaded($Process) {
    $modules = try { @($Process.Modules | ForEach-Object ModuleName | Where-Object { $_ }) } catch { @() }
    if ($modules) { return $modules -contains 'doa_testkit_win64.dll' }
    $log = Join-Path $env:APPDATA 'TS3Client\doa-testkit\out.log'
    if ((Test-Path $log) -and (Select-String -Path $log -Pattern " READY pid=$($Process.Id)\b" -Quiet)) { return $true }
    return Test-Path (Join-Path (Get-TS3PluginDir) 'doa_testkit_win64.dll')
}

# Closes TeamSpeak and waits until it is gone. Returns $true if it was running.
#  1. When doa_testkit is loaded: its "quit" command, i.e. TeamSpeak's own Quit. A clean shutdown: plugins run
#     ts3plugin_shutdown and settings are saved. When the testkit refuses (a real server connection, an open window) or
#     does not answer, TeamSpeak stays open, unless -Force.
#     Without the testkit nobody can tell whether it is connected: it stays open, too, unless -Force.
#  2. WM_CLOSE to the main window (enough when TeamSpeak does not minimise to the tray).
#  3. Only with -Force: Stop-Process -Force. A hard kill: connections drop without a goodbye (a real server keeps a
#     ghost client until it times out), settings may not be saved, and no plugin sees ts3plugin_shutdown.
function Stop-TS3Client([switch]$Force, [int]$TimeoutSec = 15) {
    $procs = @(Get-Process ts3client_win64 -ErrorAction SilentlyContinue)
    if (-not $procs) { return $false }
    if ($procs | Where-Object { Test-TestkitLoaded $_ }) {
        $quit = if ($Force) { 'quit force' } else { 'quit' }
        # no answer: once more (a testkit that was just starting ignores commands older than its start)
        for ($try = 1; $try -le 2; $try++) {
            $answer = & pwsh -NoProfile -File (Join-Path $PSScriptRoot 'e2e.ps1') $quit -TimeoutSec 10
            $code = $LASTEXITCODE
            if ($code -eq 0 -or $code -eq 1) { break }
            if (-not (Get-Process ts3client_win64 -ErrorAction SilentlyContinue)) { return $true }
        }
        if ($code -eq 0) {
            Write-Host 'TeamSpeak is quitting (its own Quit, through doa_testkit)...'
            if (Wait-TS3ClientExit $TimeoutSec) { return $true }
            Write-Host "TeamSpeak did not quit in $TimeoutSec s." -ForegroundColor Yellow
        } elseif (-not $Force) {
            if ("$answer" -match 'real server') { throw "TeamSpeak is connected to a real server ($answer). Disconnect it first, or use -Force." }
            if ($code -eq 1) { throw "doa_testkit does not quit TeamSpeak ($answer). Settle that first, or use -Force." }
            throw ("doa_testkit did not answer ($answer), so TeamSpeak may be connected to a real server: it stays open. " +
                   'Try again, quit TeamSpeak yourself (tray icon > Quit), or use -Force.')
        }
    } elseif (-not $Force) {
        throw 'TeamSpeak is running, and without doa_testkit it cannot be seen whether it is connected to a server. Quit it yourself (tray icon > Quit), or use -Force.'
    }
    Write-Host 'Closing TeamSpeak (WM_CLOSE)...'
    Get-Process ts3client_win64 -ErrorAction SilentlyContinue | ForEach-Object { [void]$_.CloseMainWindow() }
    if (Wait-TS3ClientExit 8) { return $true }
    if (-not $Force) {
        throw ('TeamSpeak is still running (minimised to the tray?). Quit it yourself (tray icon > Quit), or run again ' +
               'with -Force to kill it (connections drop without a goodbye; no plugin sees ts3plugin_shutdown).')
    }
    Write-Host 'TeamSpeak did not close: killed (-Force). Its plugins did not run ts3plugin_shutdown.' -ForegroundColor Yellow
    try { Get-Process ts3client_win64 -ErrorAction SilentlyContinue | Stop-Process -Force }
    catch { throw "TeamSpeak could not be killed ($_). If it runs as administrator, quit it yourself (tray icon > Quit)." }
    if (-not (Wait-TS3ClientExit 5)) { throw 'TeamSpeak was killed but its process is still there.' }
    Start-Sleep -Milliseconds 500
    return $true
}

# Runs one of these scripts (a name in this folder, or a full path) in its own process. What it writes is shown only when
# it fails; then -Failed is thrown.
function Invoke-DevScript([Parameter(Mandatory)] [string]$Script, [string[]]$Arguments = @(), [Parameter(Mandatory)] [string]$Failed) {
    $path = if ([IO.Path]::IsPathRooted($Script)) { $Script } else { Join-Path $PSScriptRoot $Script }
    $lines = & pwsh -NoProfile -File $path @Arguments 2>&1
    if (-not $LASTEXITCODE) { return }
    $lines | ForEach-Object { Write-Host "$_" }
    throw $Failed
}

# A value inside a ServerQuery command (a password, a nickname, a reason): its special characters are escaped.
function ConvertTo-QueryValue([string]$Text) {
    $Text = $Text.Replace('\', '\\').Replace('/', '\/').Replace(' ', '\s').Replace('|', '\p')
    $Text.Replace("`a", '\a').Replace("`b", '\b').Replace("`f", '\f').Replace("`n", '\n').Replace("`r", '\r').Replace("`t", '\t').Replace("`v", '\v')
}

# Deletes every ban of the local test server: one left by an earlier test would keep a bot out.
function Clear-TestServerBans {
    $r = & pwsh -NoProfile -File (Join-Path $PSScriptRoot 'tsquery.ps1') 'bandelall'
    if ($LASTEXITCODE -and "$r" -notmatch 'error id=1281\b') { throw "tsquery bandelall failed: $($r -join ' ')" }  # 1281: no bans
}

# The archived DLL+PDB folders of DOA Plugin and the testkit (.local\symbols\<plugin>\<version>-<timestamp>), newest first within a version.
function Get-SymbolDirs([string]$Root = (Join-Path $RepoRoot '.local\symbols')) {
    foreach ($plugin in 'doa_plugin', 'doa_testkit') {
        Get-ChildItem (Join-Path $Root $plugin) -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | ForEach-Object FullName
    }
}

# The DOA data folder of end-to-end sessions (git-ignored): the user's own %APPDATA%\TS3Client\doa-plugin stays untouched.
$E2EDataDir = Join-Path $RepoRoot '.local\e2e-data'

# Starts TeamSpeak. -E2E: DOA Plugin keeps its data in $E2EDataDir. (A command-line option, not an environment variable:
# TeamSpeak's manifest asks for uiAccess, so Windows starts it through a service, with a fresh environment.)
function Start-TS3Client([switch]$E2E) {
    $exe = Get-TS3ClientExe
    if (-not $exe) { throw 'TeamSpeak 3 client not found' }
    if (-not $E2E) { Start-Process $exe; return }
    New-Item -ItemType Directory -Force $E2EDataDir | Out-Null
    Start-Process $exe -ArgumentList "`"--doa-data=$E2EDataDir`""
}

# Waits until something listens on 127.0.0.1:$Port (no connection is made). $Alive: a check that the server process
# still runs (a crashed start fails at once instead of after the timeout).
function Wait-TcpListener([int]$Port, [int]$TimeoutSec = 20, [scriptblock]$Alive = { $true }) {
    $end = (Get-Date).AddSeconds($TimeoutSec)
    do {
        $listening = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners() |
            Where-Object { $_.Port -eq $Port }
        if ($listening) { return $true }
        if (-not (& $Alive)) { return $false }
        Start-Sleep -Milliseconds 250
    } while ((Get-Date) -lt $end)
    return $false
}

# Runs a program with arguments (quoted as needed) and returns its stdout + stderr text. TimedOut = $true when it
# did not finish in time: it is killed and the text is what it wrote until then.
function Invoke-ProcessWithTimeout([string]$FilePath, [string[]]$Arguments, [int]$TimeoutSec) {
    $psi = [Diagnostics.ProcessStartInfo]::new($FilePath)
    foreach ($a in $Arguments) { $psi.ArgumentList.Add($a) }
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $p = [Diagnostics.Process]::Start($psi)
    try {
        $out = $p.StandardOutput.ReadToEndAsync()
        $err = $p.StandardError.ReadToEndAsync()
        $done = $p.WaitForExit($TimeoutSec * 1000)
        if (-not $done) {
            try { $p.Kill($true) } catch { }
            [void]$p.WaitForExit(5000)
        }
        [void][Threading.Tasks.Task]::WaitAll(@($out, $err), 5000)
        $text = $(if ($out.IsCompleted) { $out.Result }) + $(if ($err.IsCompleted) { $err.Result })
        return [pscustomobject]@{ Text = $text; TimedOut = -not $done; ExitCode = $(if ($done) { $p.ExitCode } else { $null }) }
    } finally { $p.Dispose() }
}

# The next zip signature "PK<c><d>" at or after $From: local header (Kind 34), data descriptor (78) or central
# directory (12); $null if none. [Array]::IndexOf jumps to the next "P" natively (a byte loop is very slow).
function Find-ZipSig([byte[]]$B, [int]$From) {
    $i = $From
    while ($i -ge 0 -and $i -le $B.Length - 4) {
        $i = [Array]::IndexOf($B, [byte]0x50, $i)
        if ($i -lt 0 -or $i -gt $B.Length - 4) { return $null }
        if ($B[$i + 1] -eq 0x4b) {
            $kind = '{0}{1}' -f $B[$i + 2], $B[$i + 3]
            if ($kind -in '34', '78', '12') { return [pscustomobject]@{ At = $i; Kind = $kind } }
        }
        $i++
    }
    return $null
}

# Where an entry's data ends when its local header does not say (data descriptor): at a descriptor whose size field
# matches the distance, so a "PK" inside the compressed data does not cut it. Exact = $false: no such descriptor (a
# truncated zip): the first signature after the data start, or the end of the file.
function Find-ZipEntryEnd([byte[]]$B, [int]$Start) {
    $first = -1
    $j = $Start
    while ($s = Find-ZipSig $B $j) {
        if ($s.Kind -eq '78' -and $s.At + 16 -le $B.Length -and [BitConverter]::ToUInt32($B, $s.At + 8) -eq [uint32]($s.At - $Start)) {
            return @{ End = $s.At; Next = $s.At + 16; Exact = $true }
        }
        if ($s.Kind -ne '78' -and $s.At -ge $Start + 12 -and [BitConverter]::ToUInt32($B, $s.At - 8) -eq [uint32]($s.At - 12 - $Start)) {
            return @{ End = $s.At - 12; Next = $s.At; Exact = $true }  # a descriptor without its signature
        }
        if ($first -lt 0) { $first = $s.At }
        $j = $s.At + 1
    }
    if ($first -lt 0) { $first = $B.Length }
    return @{ End = $first; Next = $first; Exact = $false }
}

# Extracts a zip whose central directory was never written (TeamSpeak's crash reporter closed early) from the
# entries' local headers.
function Expand-BrokenZip([string]$Zip, [string]$OutDir) {
    New-Item -ItemType Directory -Force $OutDir | Out-Null
    $b = [IO.File]::ReadAllBytes($Zip)
    $i = 0
    while ($sig = Find-ZipSig $b $i) {
        if ($sig.Kind -eq '12') { break }  # the central directory: no more entries
        $h = $sig.At
        if ($sig.Kind -ne '34' -or $h + 30 -gt $b.Length) { $i = $h + 4; continue }
        $flags = [BitConverter]::ToUInt16($b, $h + 6)
        $method = [BitConverter]::ToUInt16($b, $h + 8)
        $csize = [BitConverter]::ToUInt32($b, $h + 18)
        $nlen = [BitConverter]::ToUInt16($b, $h + 26)
        $xlen = [BitConverter]::ToUInt16($b, $h + 28)
        $start = $h + 30 + $nlen + $xlen
        if ($start -gt $b.Length) { break }
        $name = [Text.Encoding]::UTF8.GetString($b, $h + 30, $nlen)
        if ($csize -eq 0 -or ($flags -band 8)) {
            $span = Find-ZipEntryEnd $b $start
            $end = $span.End
            $next = $span.Next
            # deflate data stops by itself: without a matching descriptor, never cut it at a "PK" inside the data
            if ($method -eq 8 -and -not $span.Exact) { $end = $b.Length }
        } else {
            $end = [Math]::Min([long]$b.Length, [long]$start + $csize)
            $next = $end
        }
        $file = [IO.Path]::GetFileName($name)
        if ($file) {
            $out = Join-Path $OutDir $file
            $len = [int]($end - $start)
            if ($method -eq 8) {
                $ms = [IO.MemoryStream]::new($b, $start, $len, $false)
                $ds = [IO.Compression.DeflateStream]::new($ms, [IO.Compression.CompressionMode]::Decompress)
                $fs = [IO.File]::Create($out)
                try { $ds.CopyTo($fs) } catch { } finally { $fs.Dispose(); $ds.Dispose(); $ms.Dispose() }
            } else {
                $data = New-Object byte[] $len
                [Array]::Copy($b, $start, $data, 0, $len)
                [IO.File]::WriteAllBytes($out, $data)
            }
        }
        $i = [Math]::Max([long]$next, [long]$h + 4)
    }
}
