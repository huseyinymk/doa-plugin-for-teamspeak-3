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
  Tests of the development scripts (ctest "dev_scripts"). Nothing here touches the real TeamSpeak or the test server:
  Get-Process, Stop-Process and pwsh are replaced, APPDATA is a temporary folder, and tsquery.ps1 talks to a fake
  ServerQuery on a spare port.
#>
$ErrorActionPreference = 'Stop'
$scripts = Split-Path -Parent $PSScriptRoot
$realPwsh = (Get-Command pwsh -CommandType Application | Select-Object -First 1).Source
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('doa-dev-scripts-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Force $tmp | Out-Null
$oldAppData = $env:APPDATA
$env:APPDATA = Join-Path $tmp 'AppData'
$global:failures = 0

function Assert([bool]$Ok, [string]$What) {
    if ($Ok) { "  ok    $What" } else { $global:failures++; "  FAIL  $What" }
}
function Get-Thrown([scriptblock]$Code) { try { $null = & $Code; '' } catch { "$_" } }

. (Join-Path $scripts 'Common.ps1')

# ---------------------------------------------------------------- mocks
$global:procs = @()     # the running "TeamSpeak"
$global:answers = @()   # what each e2e.ps1 call answers: @{ Code; Text; Quits }
$global:calls = @()     # what happened, in order
function Get-Process { [CmdletBinding()] param([Parameter(Position = 0)] $Name, $Id) $global:procs }
function Stop-Process { [CmdletBinding()] param([Parameter(ValueFromPipeline)] $InputObject, [switch] $Force) process { $global:calls += 'kill'; $global:procs = @() } }
function Start-Sleep { [CmdletBinding()] param([Parameter(Position = 0)] $Seconds, $Milliseconds) [Threading.Thread]::Sleep(5) }
function pwsh {
    $global:calls += "e2e:$($args[3])"
    $a = $global:answers | Select-Object -First 1
    $global:answers = @($global:answers | Select-Object -Skip 1)
    if ($a.Quits) { $global:procs = @() }
    $global:LASTEXITCODE = $a.Code
    $a.Text
}
function New-FakeTeamSpeak($Modules) {
    $p = [pscustomobject]@{ Id = 4711; ProcessName = 'ts3client_win64'; Modules = $Modules }
    $p | Add-Member ScriptMethod CloseMainWindow { $global:calls += 'wm_close'; $global:procs = @(); $true }
    $global:procs = @($p); $global:calls = @()
}
$withKit = @([pscustomobject]@{ ModuleName = 'ts3client_win64.exe' }, [pscustomobject]@{ ModuleName = 'doa_testkit_win64.dll' })
$withoutKit = @([pscustomobject]@{ ModuleName = 'ts3client_win64.exe' })
$kitDir = Join-Path $env:APPDATA 'TS3Client\doa-testkit'

try {
    'every script parses'
    foreach ($f in Get-ChildItem $scripts -Filter *.ps1 -Recurse) {
        $errors = $null
        [void][Management.Automation.Language.Parser]::ParseFile($f.FullName, [ref]$null, [ref]$errors)
        Assert (-not $errors) "$($f.Name) $($errors | Select-Object -First 1)"
        # without it, Windows PowerShell 5.1 stops somewhere in the middle; it also reads a script without BOM in the PC's code page
        Assert ((Get-Content $f.FullName) -contains '#requires -Version 7.0') "$($f.Name) says that it needs PowerShell 7"
    }

    'Get-TS3ClientExe, Get-TS3PluginDir'
    $gone = Join-Path $tmp 'removed'; $here = Join-Path $tmp 'Program Files\TeamSpeak 3 Client'
    New-Item -ItemType Directory -Force $here | Out-Null; Set-Content (Join-Path $here 'ts3client_win64.exe') 'x'
    $global:registry = @{ HKCU = @{ '(default)' = $gone; ConfigLocation = '0' }; HKLM = @{ '(default)' = $here; ConfigLocation = '0' } }
    function Get-ItemProperty { [CmdletBinding()] param([Parameter(Position = 0)] $Path) [pscustomobject]$global:registry[$Path.Substring(0, 4)] }
    Assert ((Get-TS3ClientExe) -eq (Join-Path $here 'ts3client_win64.exe')) 'an installation for all users is found although a removed one is still in the registry'
    Assert ((Get-TS3PluginDir) -eq (Join-Path $env:APPDATA 'TS3Client\plugins')) 'the plugin folder of the user'
    $drive = 'Q', 'X', 'Y' | Where-Object { -not (Test-Path "${_}:\") } | Select-Object -First 1
    $global:registry.HKCU.'(default)' = "${drive}:\TeamSpeak 3 Client"
    Assert ((Get-TS3ClientExe) -eq (Join-Path $here 'ts3client_win64.exe')) 'also when the removed one was on a drive that is gone'
    $global:registry.HKLM.ConfigLocation = '1'
    $why = Get-Thrown { Get-TS3PluginDir }
    Assert ($why -match 'ConfigLocation') "settings kept elsewhere: $why"
    'verify-qt-imports.ps1 without TeamSpeak'
    $global:registry = @{}
    $old = $env:LOCALAPPDATA, $env:ProgramFiles, $env:CI
    try {
        $env:LOCALAPPDATA = $env:ProgramFiles = Join-Path $tmp 'nothing here'
        $env:CI = 'true'
        $why = Get-Thrown { $script:shown = & (Join-Path $scripts 'verify-qt-imports.ps1') -Dll 'none.dll' 6>&1 }
        Assert (-not $why -and "$script:shown" -match 'SKIPPED') "a build server has no TeamSpeak: the check is skipped, and says so: $why"
        $env:CI = $null
        $why = Get-Thrown { & (Join-Path $scripts 'verify-qt-imports.ps1') -Dll 'none.dll' }
        Assert ($why -match 'TeamSpeak 3 client not found') "anywhere else the build stops: $why"
    } finally { $env:LOCALAPPDATA, $env:ProgramFiles, $env:CI = $old }
    Remove-Item Function:\Get-ItemProperty

    'Stop-TS3Client'
    $global:procs = @()
    Assert ((Stop-TS3Client) -eq $false) 'TeamSpeak is not running'

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 0; Text = 'OK c1 quitting'; Quits = $true })
    Assert ((Stop-TS3Client) -and "$calls" -eq 'e2e:quit') 'the testkit quits it'

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 1; Text = 'FAIL c1 1 real server connection(s) open' })
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'real server' -and "$calls" -eq 'e2e:quit') "a real server is refused: $why"

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 1; Text = "FAIL c1 the modal window OptionsDialog is open" })
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'OptionsDialog' -and $calls -notcontains 'wm_close') "any other refusal is final, too: $why"

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 2; Text = 'TIMEOUT c1 quit' }, @{ Code = 2; Text = 'TIMEOUT c2 quit' })
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'did not answer' -and $calls -notcontains 'wm_close' -and $calls -notcontains 'kill') "no answer: TeamSpeak stays open: $why"

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 2; Text = 'TIMEOUT c1 quit' }, @{ Code = 0; Text = 'OK c2 quitting'; Quits = $true })
    Assert ((Stop-TS3Client) -and "$calls" -eq 'e2e:quit e2e:quit') 'a command written before the testkit was ready is sent again'

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 2; Text = 'TIMEOUT c1 quit'; Quits = $true })
    Assert ((Stop-TS3Client) -and "$calls" -eq 'e2e:quit') 'it quit without an answer'

    New-FakeTeamSpeak $withKit; $global:answers = @(@{ Code = 2; Text = 'TIMEOUT' }, @{ Code = 2; Text = 'TIMEOUT' })
    Assert ((Stop-TS3Client -Force) -and $calls -contains 'e2e:quit force' -and $calls -contains 'wm_close') '-Force goes on without an answer'

    New-FakeTeamSpeak $withoutKit
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'cannot be seen' -and -not $calls) "no testkit, so nobody knows whether it is connected: it stays open: $why"
    New-FakeTeamSpeak $withoutKit
    Assert ((Stop-TS3Client -Force) -and "$calls" -eq 'wm_close') 'no testkit, -Force: WM_CLOSE'

    # a TeamSpeak that runs as administrator: an ordinary shell cannot read its module list
    New-FakeTeamSpeak $null
    New-Item -ItemType Directory -Force $kitDir | Out-Null
    Set-Content (Join-Path $kitDir 'out.log') '2026-12-04T01:00:00.000 READY pid=4711'
    $global:answers = @(@{ Code = 1; Text = 'FAIL c1 1 real server connection(s) open' })
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'real server' -and $calls -notcontains 'wm_close') 'module list not readable: the testkit is found by its log'
    Set-Content (Join-Path $kitDir 'out.log') '2026-12-04T01:00:00.000 READY pid=47110'
    New-FakeTeamSpeak $null
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'cannot be seen' -and -not $calls) 'module list not readable, the log is of another process, no testkit installed: it stays open'
    New-Item -ItemType Directory -Force (Get-TS3PluginDir) | Out-Null
    Set-Content (Join-Path (Get-TS3PluginDir) 'doa_testkit_win64.dll') 'x'
    New-FakeTeamSpeak $null; $global:answers = @(@{ Code = 2; Text = 'TIMEOUT' }, @{ Code = 2; Text = 'TIMEOUT' })
    $why = Get-Thrown { Stop-TS3Client }
    Assert ($why -match 'did not answer' -and $calls -notcontains 'wm_close') 'module list not readable, testkit installed: not closed blindly'
    Remove-Item Function:\pwsh, Function:\Get-Process, Function:\Stop-Process, Function:\Start-Sleep

    'ConvertTo-QueryValue'
    Assert ((ConvertTo-QueryValue 'plain123+') -ceq 'plain123+') 'plain text is not changed'
    Assert ((ConvertTo-QueryValue 'a b/c|d\e') -ceq 'a\sb\/c\pd\\e') 'space, slash, pipe, backslash'
    Assert ((ConvertTo-QueryValue "x`ty`nz") -ceq 'x\ty\nz') 'tab and line break'

    'tsquery.ps1 (fake ServerQuery)'
    $listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0)
    $listener.Start()
    $port = $listener.LocalEndpoint.Port
    $got = [Collections.Concurrent.ConcurrentQueue[string]]::new()
    $server = [powershell]::Create().AddScript({
        param($listener, $got)
        while ($true) {
            $c = $listener.AcceptTcpClient()
            $r = [IO.StreamReader]::new($c.GetStream()); $w = [IO.StreamWriter]::new($c.GetStream()); $w.NewLine = "`n"; $w.AutoFlush = $true
            $w.WriteLine('TS3'); $w.WriteLine('Welcome')
            while ($null -ne ($l = $r.ReadLine())) {
                $got.Enqueue($l)
                if ($l -eq 'quit') { break }
                if ($l -eq 'bandelall') { $w.WriteLine('error id=1281 msg=database\sempty\sresult\sset') } else { $w.WriteLine('error id=0 msg=ok') }
            }
            $c.Dispose()
        }
    }).AddArgument($listener).AddArgument($got)
    $null = $server.BeginInvoke()
    $pwFile = Join-Path $tmp 'serveradmin.txt'
    Set-Content $pwFile 'p w/1|2\3'
    $out = & $realPwsh -NoProfile -File (Join-Path $scripts 'tsquery.ps1') -Port $port -PasswordFile $pwFile 'version' 2>&1
    Assert ($LASTEXITCODE -eq 0) "exit code 0: $($out -join ' / ')"
    Assert (@($got)[0] -ceq 'login serveradmin p\sw\/1\p2\\3') "the password is escaped: $(@($got)[0])"
    $out = & $realPwsh -NoProfile -File (Join-Path $scripts 'tsquery.ps1') -Port $port -PasswordFile $pwFile 'bandelall' 2>&1
    Assert ($LASTEXITCODE -eq 1 -and "$out" -match 'error id=1281') 'an error answer is exit code 1, with the answer'
    $listener.Stop()

    'Clear-TestServerBans'
    function pwsh { $global:calls += "$args"; $global:LASTEXITCODE = $global:banAnswer.Code; $global:banAnswer.Text }
    foreach ($case in @(@{ Code = 0; Text = 'error id=0 msg=ok'; Throws = $false }, @{ Code = 1; Text = 'error id=1281 msg=database\sempty\sresult\sset'; Throws = $false },
                        @{ Code = 1; Text = 'error id=2568 msg=insufficient\sclient\spermissions'; Throws = $true }, @{ Code = 1; Text = ''; Throws = $true })) {
        $global:banAnswer = $case; $global:calls = @()
        $why = Get-Thrown { Clear-TestServerBans }
        Assert ([bool]$why -eq $case.Throws -and "$calls" -match 'tsquery\.ps1 bandelall$') "'$($case.Text)' -> throws: $($case.Throws)"
    }
    Remove-Item Function:\pwsh

    'Invoke-DevScript'
    Set-Content (Join-Path $tmp 'good.ps1') "'noise'; exit 0"
    Set-Content (Join-Path $tmp 'bad.ps1') "param(`$x) Write-Host `"error C2065 `$x`"; throw 'step failed'"
    $quiet = Invoke-DevScript (Join-Path $tmp 'good.ps1') -Failed 'no' 6>&1
    Assert (-not $quiet) 'a step that works is silent'
    $script:why = ''
    $shown = & { try { Invoke-DevScript (Join-Path $tmp 'bad.ps1') @('abc') -Failed 'build failed' } catch { $script:why = "$_" } } 6>&1
    Assert ($script:why -match 'build failed') 'a step that fails throws'
    Assert (($shown -join "`n") -match 'error C2065 abc' -and ($shown -join "`n") -match 'step failed') 'and shows what it wrote'

    'new-plugin.ps1'
    $repo = Join-Path $tmp 'repo'
    New-Item -ItemType Directory -Force (Join-Path $repo 'plugins'), (Join-Path $repo 'scripts') | Out-Null
    Copy-Item (Join-Path $scripts 'new-plugin.ps1'), (Join-Path $scripts 'Common.ps1') (Join-Path $repo 'scripts')
    Copy-Item (Join-Path (Split-Path $scripts) 'plugins\hello_world') (Join-Path $repo 'plugins') -Recurse
    & $realPwsh -NoProfile -File (Join-Path $repo 'scripts\new-plugin.ps1') -Name afk_mover -DisplayName 'AFK Mover' | Out-Null
    Assert ($LASTEXITCODE -eq 0) 'exit code 0'
    $code = Get-Content (Join-Path $repo 'plugins\afk_mover\src\main.cpp') -Raw
    Assert ($code -cnotmatch 'hello' -and $code -match 'return "afk_mover";' -and $code -match 'try typing /afk_mover') 'its command has the new name everywhere'
    $cmake = Get-Content (Join-Path $repo 'plugins\afk_mover\CMakeLists.txt') -Raw
    Assert ($cmake -match 'add_ts3_plugin\(afk_mover' -and $cmake -match 'NAME "AFK Mover"') 'CMakeLists.txt names it'
    foreach ($text in $code, $cmake) { Assert ($text -match 'SPDX-License-Identifier: GPL-3.0-only') 'the license header is there' }

    'release-files.ps1'
    $rel = Join-Path $tmp 'release'
    New-Item -ItemType Directory -Force (Join-Path $rel 'plugins/doa_plugin'), (Join-Path $rel 'build/packages'), (Join-Path $rel 'build/release') | Out-Null
    Set-Content (Join-Path $rel 'plugins/doa_plugin/CMakeLists.txt') "# x`nset(DOA_VERSION 1.2.3)`n"
    $links = "[1.2.3]: https://example.org/v1.2.3`n[1.2.2]: https://example.org/v1.2.2`n"
    Set-Content (Join-Path $rel 'CHANGELOG.md') "# Changelog`n`n## [1.2.3] - 2027-01-31`n`nNew: **this**.`n`n### Added`n`n- and [that](x)`n`n## [1.2.2] - 2026-12-31`n`nold`n`n$links"
    Set-Content (Join-Path $rel 'build/packages/doa_plugin-1.2.3.ts3_plugin') 'package'
    Set-Content (Join-Path $rel 'build/packages/doa_plugin-1.2.2.ts3_plugin') 'an older package'
    Set-Content (Join-Path $rel 'build/release/left-over.txt') 'of an earlier run'
    & (Join-Path $scripts 'release-files.ps1') -Tag v1.2.3 -Root $rel | Out-Null
    $names = (Get-ChildItem (Join-Path $rel 'build/release') | Sort-Object Name).Name
    Assert ("$names" -eq 'doa_plugin-1.2.3.ts3_plugin notes.md') "exactly the files of the release: $names"
    $notes = Get-Content (Join-Path $rel 'build/release/notes.md') -Raw
    Assert ($notes -match '^New: \*\*this\*\*\.\n\n### Added\n\n- and \[that\]\(x\)\n\n## Install\n' -and $notes -notmatch '\bold\b|example\.org') 'its text is the section of this version'
    foreach ($bad in 'v1.2.4', '1.2.3', 'v1.2.3-beta') { Assert ((Get-Thrown { & (Join-Path $scripts 'release-files.ps1') -Tag $bad -Root $rel }) -match 'does not name the version') "the tag $bad is refused" }
    Set-Content (Join-Path $rel 'CHANGELOG.md') "# Changelog`n`n## [1.2.3] - 2027-01-31`n`nonly one`n`n[1.2.3]: https://example.org/v1.2.3`n"
    & (Join-Path $scripts 'release-files.ps1') -Tag v1.2.3 -Root $rel | Out-Null
    Assert ((Get-Content (Join-Path $rel 'build/release/notes.md') -Raw) -match '^only one\n\n## Install\n') 'the links at the end are not part of the text'
    foreach ($other in '## [1.2.30] - 2027-01-31', '## [1.2.3]', '## v1.2.3') {
        Set-Content (Join-Path $rel 'CHANGELOG.md') "# Changelog`n`n$other`n`ntext`n"
        Assert ((Get-Thrown { & (Join-Path $scripts 'release-files.ps1') -Tag v1.2.3 -Root $rel }) -match 'no text about 1\.2\.3') "'$other' is not the section of 1.2.3"
    }

    'check-license.ps1'
    $lic = Join-Path $tmp 'license'
    [void](New-Item -ItemType Directory $lic)
    Copy-Item (Join-Path $scripts '../CMakeLists.txt') $lic
    & git -C $lic init -q
    Set-Content (Join-Path $lic 'mine.svg') '<svg/>'
    $said = & pwsh -NoProfile -File (Join-Path $scripts 'check-license.ps1') -Root $lic *>&1
    Assert ($LASTEXITCODE -eq 1 -and "$said" -match 'mine\.svg') 'a new file without the notice is found'
    Add-Content (Join-Path $lic '.git/info/exclude') '/mine.svg'
    & pwsh -NoProfile -File (Join-Path $scripts 'check-license.ps1') -Root $lic *>&1 | Out-Null
    Assert ($LASTEXITCODE -eq 0) 'a file that git ignores does not count'
    Remove-Item (Join-Path $lic '.git') -Recurse -Force
    & pwsh -NoProfile -File (Join-Path $scripts 'check-license.ps1') -Root $lic *>&1 | Out-Null
    Assert ($LASTEXITCODE -eq 1) 'without git every file counts'

    'Get-SymbolDirs'
    $sym = Join-Path $tmp 'symbols'
    foreach ($d in 'doa_plugin\0.6.0-20261203010101', 'doa_plugin\0.6.0-20261204010101', 'doa_testkit\0.1.0-20261204010101', 'other\1.0-1') { New-Item -ItemType Directory -Force (Join-Path $sym $d) | Out-Null }
    $dirs = @(Get-SymbolDirs $sym)
    Assert ($dirs.Count -eq 3 -and $dirs[0] -like '*0.6.0-20261204010101' -and $dirs[2] -like '*doa_testkit\0.1.0-*') 'DOA Plugin (newest first) and the testkit'
    Assert (-not (Get-SymbolDirs (Join-Path $tmp 'none'))) 'no archive yet'
} finally {
    $env:APPDATA = $oldAppData
    if ($listener) { $listener.Stop() }
    if ($server) { $server.Stop(); $server.Dispose() }
    Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
}
"dev_scripts: $($global:failures) failed"
exit $(if ($global:failures) { 1 } else { 0 })
