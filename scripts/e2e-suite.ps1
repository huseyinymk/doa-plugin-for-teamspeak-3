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
  DEV ONLY: tries every DOA Plugin feature in a real TeamSpeak client against the local test server.
.DESCRIPTION
  Needs a session made by e2e-reset.ps1 (made here unless -NoReset): TeamSpeak with doa_testkit, the tester and three
  bots, DOA data in .local\e2e-data. What happened is read from the bots' events, from ServerQuery and from DOA's log,
  not from the plugin's own windows alone. A crash of TeamSpeak fails the running test.
  Exit code = number of failed tests (2 when no name matches -Only).
.EXAMPLE
  .\scripts\e2e-suite.ps1                     # everything (about 10 minutes)
  .\scripts\e2e-suite.ps1 -NoReset -Only ban  # only the tests whose name matches "ban", in the running session
#>
[CmdletBinding()]
param([string] $Only, [switch] $NoReset, [switch] $NoBuild)
$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'Common.ps1')
Set-Location $RepoRoot
if (-not $NoReset) {
    & pwsh -NoProfile -File scripts/e2e-reset.ps1 -Bots 3 -NoBuild:$NoBuild | Out-Host
    if ($LASTEXITCODE) { throw 'e2e-reset failed' }
}

# ---------------------------------------------------------------- helpers
$script:fail = @()
$results = [Collections.Generic.List[object]]::new()

function E([string] $c, [int] $t = 20) { ((& (Join-Path $PSScriptRoot 'e2e.ps1') $c -TimeoutSec $t) -join ' ') -replace '^\S+T\S+ ', '' -replace '^(OK|FAIL) \S+ ?', '$1 ' }
function V([string] $c) { (E $c) -replace '^(OK|FAIL) ', '' }  # only the value of an answer
function Q([string] $c) { (& (Join-Path $PSScriptRoot 'tsquery.ps1') $c) -join ' ' }
function Need([bool] $ok, [string] $what) { if (-not $ok) { $script:fail += $what } }
function Until([scriptblock] $cond, [int] $sec = 10) { $end = (Get-Date).AddSeconds($sec); do { if (& $cond) { return $true }; Start-Sleep -Milliseconds 300 } while ((Get-Date) -lt $end); return $false }
function Dumps { @(Get-ChildItem "$env:APPDATA\TS3Client\crashdumps" -Recurse -File -Include *.dmp, *.zip -ErrorAction SilentlyContinue).Count }
function Alive { [bool](Get-Process ts3client_win64 -ErrorAction SilentlyContinue) }

# events of the bots since $script:t0 that match
function Ev([string] $pattern) {
    $sec = [int][Math]::Ceiling(((Get-Date) - $script:t0).TotalSeconds) + 1
    @(& (Join-Path $PSScriptRoot 'e2e.ps1') 'events' -Since $sec | Where-Object { $_ -match $pattern -and $_ -match '^(\S+) ' -and [datetime]::Parse($Matches[1]) -ge $script:t0 })
}
function WaitEv([string] $pattern, [int] $count = 1, [int] $sec = 10) { Until { @(Ev $pattern).Count -ge $count } $sec }
# DOA's log since $script:t0
function Doa([string] $pattern) {
    $p = Join-Path $E2EDataDir "logs\doa-$(Get-Date -Format yyyy-MM-dd).log"
    if (-not (Test-Path $p)) { return @() }
    @(Get-Content $p | Where-Object { $_ -match '^(\d{4}-\d\d-\d\d \S+) ' -and [datetime]::ParseExact($Matches[1], 'yyyy-MM-dd HH:mm:ss.fff', $null) -ge $script:t0 } | Where-Object { $_ -match $pattern })
}
function WaitDoa([string] $pattern, [int] $sec = 15) { Until { @(Doa $pattern).Count -gt 0 } $sec }

# what TeamSpeak itself logged as wrong since $script:t0 (its log has UTC times)
function TsErrors {
    $log = Get-ChildItem "$env:APPDATA\TS3Client\logs\ts3client_*.log" | Sort-Object LastWriteTime | Select-Object -Last 1
    $from = $script:t0.ToUniversalTime().ToString('yyyy-MM-dd HH:mm:ss.ffffff', [cultureinfo]::InvariantCulture)
    @(Get-Content $log.FullName | Where-Object { $_ -match '^(\d{4}-\d\d-\d\d \S+?)\|(ERROR|WARNING|CRITICAL) *\|' -and $Matches[1] -ge $from } |
        Where-Object { $_ -notmatch 'Error querying output muted status: 1799' })  # TeamSpeak's own when a tab is closed, also without DOA
}

function State { (V 'state') | ConvertFrom-Json }
function Client([string] $nick) { (State).clients | Where-Object nick -EQ $nick | Select-Object -First 1 }
function Channel([string] $name) { (State).channels | Where-Object name -EQ $name | Select-Object -First 1 }
function In([string] $nick, [string] $channel) { $s = State; $c = $s.channels | Where-Object name -EQ $channel | Select-Object -First 1; $n = $s.clients | Where-Object nick -EQ $nick | Select-Object -First 1; $c -and $n -and $n.channel -eq $c.id }
function Clid([string] $nick) { [regex]::Match((Q 'clientlist'), "clid=(\d+) cid=\d+ client_database_id=\d+ client_nickname=$([regex]::Escape($nick)) ").Groups[1].Value }
function Cid([string] $name) { [regex]::Match((Q 'channellist'), "cid=(\d+) pid=\d+ channel_order=\d+ channel_name=$([regex]::Escape($name.Replace(' ', '\s'))) ").Groups[1].Value }
# a line DOA (or TeamSpeak) wrote into my server chat tab; $script:chat0 = how it ended when the test began
function Chat([string] $pattern) { $c = V 'chattext 60'; $new = if ($script:chat0 -and $c.Contains($script:chat0)) { $c.Substring($c.LastIndexOf($script:chat0) + $script:chat0.Length) } else { $c }; $new -match $pattern }
function WaitChat([string] $pattern, [int] $sec = 10) { Until { Chat $pattern } $sec }
function ChatMark { $script:chat0 = V 'chattext 3' }
function Prop([string] $nick, [string] $prop) { [regex]::Match((Q "clientinfo clid=$(Clid $nick)"), "(^| )$prop=(\S*)").Groups[2].Value }
function GoTo([string] $nick, [string] $channel) { if (-not (In $nick $channel)) { [void](E "as $nick join $channel") } }
function Place([string] $tester, [string] $bots) { GoTo 'DOA-Tester' $tester; foreach ($b in 'Bot1', 'Bot2', 'Bot3') { GoTo $b $bots }; if (-not (Until { (In 'DOA-Tester' $tester) -and (In 'Bot1' $bots) -and (In 'Bot2' $bots) -and (In 'Bot3' $bots) } 6)) { throw "could not place everyone (me: $tester, bots: $bots)" } }
# all three bots connected and my own tab in front ("up" brings it there; a bot that was just banned or kicked may need
# a second try, and the test server refuses connections for a while after a burst of them)
function Up {
    for ($i = 0; $i -lt 6; $i++) {
        if ((E 'up 3' 60) -match '^OK' -and (Until { (Client 'Bot1') -and (Client 'Bot2') -and (Client 'Bot3') } 5)) { return }
        Start-Sleep 5
    }
    throw 'the bots did not come back'
}

# windows and settings pages
function Win([string] $name, [int] $sec = 6) { Until { (E "dialog $name exists") -match '^OK' } $sec }
function Gone([string] $name, [int] $sec = 6) { Until { (E "dialog $name exists") -match '^FAIL' } $sec }
function Set-W([string] $w, [string] $child, [string] $value) { $r = E "dialog $w set $child $value"; Need ($r -match '^OK') "set $child = '$value': $r" }
function Check-W([string] $w, [string] $child, [int] $on) { $r = E "dialog $w check $child $on"; Need ($r -match '^OK') "check $child ${on}: $r" }
function Click-W([string] $w, [string] $child) { $r = E "dialog $w click $child"; Need ($r -match '^OK') "click ${child}: $r" }
function Page([string] $name) { [void](E 'topmenu General Options…'); [void](Win 'doa_settings'); Set-W 'doa_settings' 'pages' $name; Start-Sleep -Milliseconds 300 }
function Ok-Settings { Click-W 'doa_settings' 'ok'; [void](Gone 'doa_settings') }
function CloseAll {
    for ($i = 0; $i -lt 8; $i++) {
        $n = [regex]::Matches((V 'windows'), "'(doa_\w+)'") | ForEach-Object { $_.Groups[1].Value } | Select-Object -Unique
        if (-not $n) { return }
        # the test kit refuses a window behind a modal one: the next one is tried then
        foreach ($w in $n) { if ((E "dialog $w close") -match '^OK') { break } }
        Start-Sleep -Milliseconds 200
    }
}
# opens a mass action's picker, fills it and runs it
function Run-Picker([string] $trigger, [hashtable] $fields = @{}, [switch] $All, [switch] $Confirm) {
    $r = E $trigger; Need ($r -match '^OK') "${trigger}: $r"
    if (-not (Win 'doa_picker')) { Need $false 'the picker did not open'; return }
    foreach ($k in $fields.Keys) { if ($fields[$k] -is [bool]) { Check-W 'doa_picker' $k ([int]$fields[$k]) } else { Set-W 'doa_picker' $k $fields[$k] } }
    if ($All) { Click-W 'doa_picker' 'selectAll' }
    Click-W 'doa_picker' 'run'
    if ($Confirm) { if (Win 'doa_confirm') { Click-W 'doa_confirm' 'yes' } else { Need $false 'no confirmation asked' } }
}

# DOA asks: yes
function Yes { foreach ($w in 'doa_question', 'doa_confirm') { if (Win $w 3) { Click-W $w 'yes'; return $true } }; return $false }

function T([string] $name, [scriptblock] $body) {
    if ($Only -and $name -notmatch $Only) { return }
    $script:fail = @(); $dumps = Dumps; ChatMark; $script:t0 = Get-Date
    try { & $body } catch { $script:fail += "exception: $($_.Exception.Message) (line $($_.InvocationInfo.ScriptLineNumber))" }
    $took = ((Get-Date) - $script:t0).TotalSeconds
    if (-not (Alive)) { $script:fail += 'TeamSpeak is gone' }
    if ((Dumps) -gt $dumps -or (Close-TS3ErrorReports -WaitSeconds 0)) { $script:fail += 'TEAMSPEAK CRASHED' }
    $bad = @(Doa 'ERROR|was disabled after|exception'); if ($bad) { $script:fail += "DOA log: $($bad[0])" }
    $bad = @(TsErrors); if ($bad) { $script:fail += "TeamSpeak's log, $($bad.Count) lines: $($bad[0])" }
    $okay = -not $script:fail
    $results.Add([pscustomobject]@{ Name = $name; Ok = $okay; Why = $script:fail -join ' | ' })
    Write-Host ("{0} {1} ({2:n0} s){3}" -f $(if ($okay) { 'PASS' } else { 'FAIL' }), $name, $took, $(if ($okay) { '' } else { ": $($script:fail -join ' | ')" })) -ForegroundColor $(if ($okay) { 'Green' } else { 'Red' })
    if (Alive) { CloseAll }
}

# ---------------------------------------------------------------- preparation
foreach ($c in 'Room', 'RoomB', 'SuiteLock pw=abc') { $r = E "mkchannel $c"; if ($r -notmatch '^OK') { throw "mkchannel ${c}: $r" } }
[void](Q 'bandelall')
Up
foreach ($b in 'Bot1', 'Bot2', 'Bot3') { foreach ($g in ((Prop $b 'client_servergroups') -split ',' | Where-Object { $_ -and $_ -ne '8' })) { [void](Q "servergroupdelclient sgid=$g cldbid=$(Prop $b 'client_database_id')") } }  # plain guests: no group protects them
Place 'Room' 'Default Channel'

# ---------------------------------------------------------------- mass actions: the whole server
T 'mass: poke all' {
    Run-Picker 'topmenu Mass Actions > Poke All Clients…' @{ message = 'suite poke' }
    Need (WaitEv 'POKE to=Bot\d from=DOA-Tester msg=suite poke' 3) 'not every bot was poked'
    Need (WaitDoa 'Poke All Clients.*3 succeeded') 'no summary'
}
T 'mass: message all' {
    Run-Picker 'topmenu Mass Actions > Message All Clients…' @{ message = 'suite message' }
    Need (WaitEv 'TEXT mode=1 .*from=DOA-Tester msg=suite message' 3) 'not every bot got the message'
}
T 'mass: offline message all' {
    Run-Picker 'topmenu Mass Actions > Offline Message All Clients…' @{ subject = 'suite'; message = 'suite offline' }
    Need (WaitDoa 'Offline Message All Clients.*3 succeeded') 'not sent to all three'
}
T 'mass: message all channels' {
    GoTo 'Bot1' 'Room'; GoTo 'Bot2' 'RoomB'
    $r = E 'topmenu Mass Actions > Message All Channels…'; Need (Win 'doa_channels_message') "window: $r"
    Set-W 'doa_channels_message' 'message' 'suite channels'; Click-W 'doa_channels_message' 'run'
    Need (WaitDoa 'Message All Channels: sent to \d+, skipped 0' 90) 'no summary'
    Need (@(Ev 'TEXT mode=2 to=Bot1 .*msg=suite channels').Count -eq 1) 'Bot1 (Room) did not get exactly one message'
    Need (@(Ev 'TEXT mode=2 to=Bot2 .*msg=suite channels').Count -eq 1) 'Bot2 (RoomB) did not get exactly one message'
    Need (Until { In 'DOA-Tester' 'Room' }) 'I am not back in my channel'
}
T 'mass: move all to my channel' {
    Place 'Room' 'Default Channel'
    Run-Picker 'topmenu Mass Actions > Move All Clients to My Channel…'
    Need (Until { (In 'Bot1' 'Room') -and (In 'Bot2' 'Room') -and (In 'Bot3' 'Room') }) 'not every bot is in my channel'
}
T 'mass: move a server group to my channel' {
    Place 'Room' 'Default Channel'
    $r = E 'topmenu Mass Actions > Move Server Group to My Channel…'; Need (Win 'doa_group_pick') "window: $r"
    Set-W 'doa_group_pick' 'group' 'Guest (8)'; Click-W 'doa_group_pick' 'ok'
    Need (Win 'doa_picker') 'no picker'; Click-W 'doa_picker' 'run'
    Need (Until { (In 'Bot1' 'Room') -and (In 'Bot3' 'Room') }) 'the guests were not moved'
}
T 'mass: kick all from their channels' {
    Place 'Room' 'RoomB'
    Run-Picker 'topmenu Mass Actions > Kick All Clients from Their Channels…' @{ reason = 'suite kick' }
    Need (WaitEv 'KICKED_CHANNEL who=Bot\d by=DOA-Tester reason=suite kick' 3) 'not every bot was kicked'
    Need (Until { In 'Bot2' 'Default Channel' }) 'Bot2 is not in the default channel'
}
T 'mass: kick all from the server' {
    Run-Picker 'topmenu Mass Actions > Kick All Clients from Server…' @{ reason = 'suite skick' } -Confirm
    Need ((WaitEv 'DISCONNECTED' 3) -and (WaitDoa 'Kick All Clients from Server: 3 succeeded')) 'not every bot was kicked'
    Up
}
T 'mass: ban all, then undo' {
    Run-Picker 'topmenu Mass Actions > Ban All Clients from Server…' @{ reason = 'suite ban'; banAmount = '5' } -Confirm
    Need ((WaitEv 'DISCONNECTED' 3) -and (WaitDoa 'Ban All Clients from Server: 3 succeeded')) 'not every bot was banned'
    Need (WaitDoa 'Mass ban created [1-9]\d* ban entries' 20) 'the run was not recorded'
    [void](E 'topmenu Mass Actions > Undo Last Mass Ban'); Need (Yes) 'Undo does not ask'
    Need (Until { (Q 'banlist') -notmatch 'reason=suite\\sban' } 20) 'bans are left after Undo'
    Up
}
T 'mass: undo never removes an earlier ban of mine' {
    [void](Q 'banadd name=SuiteKeep time=600 banreason=keepme')
    Run-Picker 'topmenu Mass Actions > Ban All Clients from Server…' @{ reason = 'suite ban2'; banAmount = '5' } -Confirm
    Need (WaitDoa 'Mass ban created [1-9]\d* ban entries' 20) 'the run was not recorded'
    [void](E 'topmenu Mass Actions > Undo Last Mass Ban'); Need (Yes) 'Undo does not ask'
    Need (Until { (Q 'banlist') -notmatch 'suite\\sban2' } 20) 'bans are left after Undo'
    Need ((Q 'banlist') -match 'keepme') 'my own earlier ban is gone'
    [void](Q 'bandelall'); Up
}
T 'mass: cancel a running action' {
    Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 1; Set-W 'doa_settings' 'page_general/floodInterval' '4000'; Ok-Settings
    Run-Picker 'topmenu Mass Actions > Poke All Clients…' @{ message = 'suite cancel' }
    Start-Sleep 1; [void](E 'topmenu Mass Actions > Cancel Running Action')
    Start-Sleep 5; Need (@(Ev 'POKE .*msg=suite cancel').Count -lt 3) 'all pokes were sent in spite of Cancel'
    Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 0; Ok-Settings
}
T 'mass: search folds Turkish letters, Select None follows it' {
    [void](E 'as Bot1 nick ALİ'); [void](E 'as Bot2 nick alı'); [void](Until { (Client 'ALİ') -and (Client 'alı') })
    [void](E 'topmenu Mass Actions > Poke All Clients…'); Need (Win 'doa_picker') 'no picker'
    Set-W 'doa_picker' 'search' 'ali'; Start-Sleep -Milliseconds 400
    $tree = V 'dialog doa_picker tree targets'; Need ($tree -match 'ALİ' -and $tree -match 'alı') "the search hides one of them: $tree"
    Click-W 'doa_picker' 'selectNone'; Start-Sleep -Milliseconds 300
    $tree = V 'dialog doa_picker tree targets'; Need ($tree -notmatch '(ALİ|alı)\[1\]') "still ticked after Select None: $tree"
    Set-W 'doa_picker' 'search' ''; Start-Sleep -Milliseconds 400
    $tree = V 'dialog doa_picker tree targets'; Need ($tree -match 'Bot3\[1\]') "a hidden row lost its tick: $tree"
    CloseAll; [void](E 'as ALİ nick Bot1'); [void](E 'as alı nick Bot2'); [void](Until { (Client 'Bot1') -and (Client 'Bot2') })
}

# ---------------------------------------------------------------- mass actions: one channel
T 'channel: message and poke its clients' {
    Place 'Room' 'RoomB'; GoTo 'Bot3' 'Default Channel'
    Run-Picker 'ctxmenu channel RoomB | Message All Clients in Channel…' @{ message = 'suite cmsg' }
    Need (WaitEv 'TEXT mode=1 to=Bot[12] .*msg=suite cmsg' 2) 'the two bots did not get it'
    CloseAll; Run-Picker 'ctxmenu channel RoomB | Poke All Clients in Channel…' @{ message = 'suite cpoke' }
    Need (WaitEv 'POKE to=Bot[12] .*msg=suite cpoke' 2) 'the two bots were not poked'
    Need (-not (Ev 'to=Bot3 .*msg=suite c')) 'Bot3 (another channel) got something'
}
T 'channel: move clients here and there' {
    Place 'Room' 'RoomB'
    Run-Picker 'ctxmenu channel RoomB | Move Clients to My Channel…'; Need (Until { (In 'Bot1' 'Room') -and (In 'Bot3' 'Room') }) 'Move Clients to My Channel'
    CloseAll; Run-Picker "ctxmenu channel RoomB | Move My Channel's Clients Here…"; Need (Until { (In 'Bot1' 'RoomB') -and (In 'Bot3' 'RoomB') }) "Move My Channel's Clients Here"
    CloseAll; Place 'Room' 'Default Channel'
    Run-Picker 'ctxmenu channel RoomB | Move All Clients from Server Here…'; Need (Until { (In 'Bot1' 'RoomB') -and (In 'Bot2' 'RoomB') }) 'Move All Clients from Server Here'
}
T 'channel: move the selected clients' {
    Place 'Default Channel' 'Room'
    $r = E 'treeselect Bot1,Bot2'; Need ($r -match '^OK') $r
    [void](E 'ctxmenu channel RoomB | Move Selected Clients Here')
    Need (Until { (In 'Bot1' 'RoomB') -and (In 'Bot2' 'RoomB') }) 'the two were not moved'; Need (In 'Bot3' 'Room') 'Bot3 was moved too'
}
T 'channel: give talk power' {
    $r = E 'mkchannel SuiteTalk tp=50'; Need ($r -match '^OK') $r
    Place 'SuiteTalk' 'SuiteTalk'
    [void](E 'ctxmenu channel SuiteTalk | Give Talk Power to Clients in Channel…'); if (Win 'doa_picker' 2) { Click-W 'doa_picker' 'run' }
    Need (Until { (Prop 'Bot1' 'client_is_talker') -eq '1' }) 'Bot1 is no talker'
    Place 'Room' 'Default Channel'
}
T 'channel: kick from channel, channel ban' {
    Place 'Room' 'RoomB'
    Run-Picker 'ctxmenu channel RoomB | Kick Clients from Channel…' @{ reason = 'suite ck' }; Need (WaitEv 'KICKED_CHANNEL who=Bot\d .*reason=suite ck' 3) 'not every bot was kicked'
    $groups = [regex]::Matches((Q 'channelgrouplist'), 'cgid=(\d+) name=(\S+) type=1') | ForEach-Object { [pscustomobject]@{ Id = $_.Groups[1].Value; Name = $_.Groups[2].Value.Replace('\s', ' ') } }
    $ban = $groups | Where-Object Name -Match 'ban|Ban' | Select-Object -First 1; if (-not $ban) { $ban = $groups | Select-Object -Last 1 }
    Page 'General'; Set-W 'doa_settings' 'page_general/channelBanGroup' "$($ban.Name) ($($ban.Id))"; Ok-Settings
    Place 'Room' 'RoomB'
    Run-Picker 'ctxmenu channel RoomB | Channel Ban Clients…' @{ reason = 'suite cban' }; if (Win 'doa_confirm' 2) { Click-W 'doa_confirm' 'yes' }
    Need (WaitDoa 'Channel Ban.*succeeded') 'no summary'
    $cid = Cid 'RoomB'; $db = Prop 'Bot1' 'client_database_id'
    Need (Until { (Q "channelgroupclientlist cid=$cid cldbid=$db") -match "cgid=$($ban.Id)" }) 'Bot1 did not get the channel ban group'
    foreach ($b in 'Bot1', 'Bot2', 'Bot3') { [void](Q "setclientchannelgroup cgid=8 cid=$cid cldbid=$(Prop $b 'client_database_id')") }
}
T 'channel: kick and ban from the server' {
    Place 'Room' 'Default Channel'; GoTo 'Bot1' 'RoomB'; [void](Until { In 'Bot1' 'RoomB' })
    Run-Picker 'ctxmenu channel RoomB | Kick Clients from Server…' @{ reason = 'suite csk' } -Confirm; Need (Until { -not (Client 'Bot1') }) 'Bot1 was not kicked'
    Need ((Client 'Bot2') -and (Client 'Bot3')) 'a bot of another channel was kicked'
    Up; Place 'Room' 'Default Channel'; GoTo 'Bot1' 'RoomB'; [void](Until { In 'Bot1' 'RoomB' })
    CloseAll; Run-Picker 'ctxmenu channel RoomB | Ban Clients from Server…' @{ reason = 'suite csb'; banAmount = '3' } -Confirm; Need (Until { (Q 'banlist') -match 'reason=suite\\scsb' -and -not (Client 'Bot1') }) 'Bot1 was not banned'
    Start-Sleep 2; [void](Q 'bandelall'); Up
}

# ---------------------------------------------------------------- protection
T 'protection: Anti Move returns me, then pauses' {
    Page 'Anti Move'; Check-W 'doa_settings' 'page_antimove/enabled' 1; Ok-Settings
    GoTo 'DOA-Tester' 'Room'; $room = Cid 'RoomB'; $me = Clid 'DOA-Tester'
    for ($i = 1; $i -le 3; $i++) { [void](Q "clientmove clid=$me cid=$room"); Need (Until { (In 'DOA-Tester' 'Room') -and @(Doa 'Returning to Room').Count -ge $i } 6) "not returned after move $i" }
    [void](Q "clientmove clid=$me cid=$room"); Need (WaitDoa 'Paused for 2 minutes') 'no pause after the fourth move'
    Page 'Anti Move'; Check-W 'doa_settings' 'page_antimove/enabled' 0; Ok-Settings
}
foreach ($a in @(@('Move back to previous channel', 'Default Channel'), @('Kick from channel', 'Default Channel'))) {
    T "protection: Stay Away — $($a[0])" {
        Place 'Room' 'Default Channel'
        Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 1; Set-W 'doa_settings' 'page_stayaway/guardAction' $a[0]; Ok-Settings
        GoTo 'Bot1' 'RoomB'; [void](E 'as Bot2 join Room')
        Need (WaitDoa '\[Stay Away\] Bot2 entered Room') 'the visitor was not noticed'
        Need (Until { In 'Bot2' $a[1] }) 'Bot2 is still in my channel'; Need (In 'Bot1' 'RoomB') 'a bystander was touched'
        Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 0; Ok-Settings
    }
}
T 'protection: Stay Away — mute locally, unmuted at plugin stop' {
    Place 'Room' 'Default Channel'
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 1; Set-W 'doa_settings' 'page_stayaway/guardAction' 'Mute locally'; Ok-Settings
    [void](E 'as Bot2 join Room'); Need (Until { (Client 'Bot2').muted -eq 1 }) 'Bot2 is not muted for me'
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 0; Ok-Settings
    Need (Until { (Client 'Bot2').muted -eq 0 }) 'Bot2 stays muted after switching it off'
}
T 'protection: a mute of mine stays, also after they come back' {
    Place 'Room' 'Default Channel'; $muted = { param($want) Until { (Client 'Bot2').muted -eq $want } 5 }
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 1; Set-W 'doa_settings' 'page_stayaway/guardAction' 'Mute locally'; Ok-Settings
    [void](E 'as Bot2 join Room'); Need (& $muted 1) 'Bot2 is not muted for me'
    [void](Q "clientkick clid=$(Clid 'Bot2') reasonid=5 reasonmsg=suite"); Up; Need (& $muted 0) 'my contacts keep the mute of DOA after they left the server muted'
    [void](E 'as Bot2 join Room'); Need (& $muted 1) 'not muted the second time'
    [void](E 'ctxmenu client Bot2 | TS:Unmute Client'); Need (& $muted 0) 'I could not unmute them'
    [void](E 'ctxmenu client Bot2 | TS:Mute Client'); Need (& $muted 1) 'I could not mute them'
    [void](E 'as Bot2 join RoomB'); [void](Until { In 'Bot2' 'RoomB' }); Start-Sleep 1; Need ((Client 'Bot2').muted -eq 1) 'DOA took back my own mute'
    [void](E 'ctxmenu client Bot2 | TS:Unmute Client'); Need (& $muted 0) 'Bot2 stays muted'
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 0; Ok-Settings
}
T 'protection: a guard mutes also after Unsubscribe and Subscribe' {
    Place 'Room' 'Default Channel'; $muted = { param($want) Until { (Client 'Bot2').muted -eq $want } 5 }
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings')
    Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 1; Set-W 'doa_settings' 'page_antichanneljoin/guardAction' 'Mute locally'; Ok-Settings
    [void](E 'as Bot2 join RoomB'); Need (& $muted 1) 'Bot2 is not muted for me'
    [void](E 'ctxmenu channel RoomB | TS:Unsubscribe from Channel'); Need (Until { -not (Client 'Bot2') } 5) 'Bot2 is still in view'
    [void](E 'ctxmenu channel RoomB | TS:Subscribe to Channel'); Need (Until { [bool](Client 'Bot2') } 5) 'Bot2 did not come back into view'
    Start-Sleep 1; Need (& $muted 1) 'the mute is lost'
    [void](E 'as Bot2 join Default Channel'); Need (& $muted 0) 'still muted outside of the channel'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 0; Ok-Settings
}
T 'protection: a guard''s message reaches somebody out of my view' {
    Place 'Room' 'RoomB'
    Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 1; Ok-Settings
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 1; Set-W 'doa_settings' 'page_stayaway/guardAction' 'Move back to previous channel'
    Check-W 'doa_settings' 'page_stayaway/notifyEnabled' 1; Set-W 'doa_settings' 'page_stayaway/notifyText' 'suite not here'; Ok-Settings
    [void](E 'ctxmenu channel RoomB | TS:Unsubscribe from Channel'); Need (Until { -not (Client 'Bot2') } 5) 'Bot2 is still in view'
    [void](E 'as Bot2 join Room'); Need (WaitEv 'to=Bot2 .*msg=suite not here') 'no message'; Need (-not (Client 'Bot2')) 'Bot2 is in view'
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/notifyEnabled' 0; Check-W 'doa_settings' 'page_stayaway/enabled' 0; Ok-Settings
    Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 0; Ok-Settings
    [void](E 'ctxmenu channel RoomB | TS:Subscribe to Channel'); Need (Until { [bool](Client 'Bot2') } 5) 'Bot2 did not come back into view'
}
T 'protection: trusted clients are left alone' {
    Place 'Room' 'Default Channel'
    [void](E 'ctxmenu client Bot1 | Add to / Remove from Trusted List'); Start-Sleep -Milliseconds 500
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 1; Set-W 'doa_settings' 'page_stayaway/guardAction' 'Move back to previous channel'; Ok-Settings
    [void](E 'as Bot1 join Room'); [void](E 'as Bot2 join Room')
    Need (Until { In 'Bot2' 'Default Channel' }) 'Bot2 was not moved back'; Need (In 'Bot1' 'Room') 'the trusted Bot1 was moved'
    Run-Picker 'topmenu Mass Actions > Poke All Clients…' @{ message = 'suite trust' }
    Need (WaitEv 'POKE to=Bot[23] .*msg=suite trust' 2) 'the others were not poked'; Need (-not (Ev 'POKE to=Bot1 .*msg=suite trust')) 'the trusted Bot1 was poked'
    [void](E 'ctxmenu client Bot1 | Add to / Remove from Trusted List')
    Page 'Stay Away'; Check-W 'doa_settings' 'page_stayaway/enabled' 0; Ok-Settings
}
T 'protection: Anti Channel Join' {
    Place 'Default Channel' 'Default Channel'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); Need (Win 'doa_settings') 'no window'
    Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 1; Set-W 'doa_settings' 'page_antichanneljoin/guardAction' 'Kick from channel'; Set-W 'doa_settings' 'page_antichanneljoin/kickReason' 'suite acj'; Ok-Settings
    [void](E 'as Bot3 join RoomB')
    Need (WaitEv 'KICKED_CHANNEL who=Bot3 by=DOA-Tester reason=suite acj') 'Bot3 was not kicked out'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 0; Ok-Settings
    [void](E 'as Bot3 join RoomB'); Start-Sleep 2; Need (In 'Bot3' 'RoomB') 'still kicked after removing the rule'
}
T 'protection: a guard rests when somebody keeps coming back, then tries again' {
    Place 'Room' 'Default Channel'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings')
    Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 1; Set-W 'doa_settings' 'page_antichanneljoin/guardAction' 'Kick from channel'; Ok-Settings
    for ($i = 0; $i -lt 14 -and -not (Doa 'keeps coming back into RoomB'); $i++) { [void](E 'as Bot1 join RoomB'); Start-Sleep -Milliseconds 400 }
    Need (WaitDoa 'Bot1 keeps coming back into RoomB: waiting 30 s' 3) 'no pause'
    Need (In 'Bot1' 'RoomB') 'thrown out during the pause'
    Need (Until { -not (In 'Bot1' 'RoomB') } 40) 'no other try after the pause'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 0; Ok-Settings
}
T 'protection: Channel Notifier' {
    Place 'Default Channel' 'Default Channel'
    [void](E 'ctxmenu channel RoomB | Channel Notifier…'); Need (Win 'doa_settings') 'no window'
    Check-W 'doa_settings' 'page_notifier/ruleEnabled' 1; Check-W 'doa_settings' 'page_notifier/messageJoiner/notifyEnabled' 1; Set-W 'doa_settings' 'page_notifier/messageJoiner/notifyText' 'suite hello {nickname}'; Ok-Settings
    [void](E 'as Bot1 join RoomB')
    Need (WaitDoa '\[notifier\] Bot1 joined RoomB') 'not noticed'; Need (WaitEv 'to=Bot1 .*msg=suite hello Bot1') 'the joiner got no message'
    [void](E 'ctxmenu channel RoomB | Channel Notifier…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_notifier/ruleEnabled' 0; Ok-Settings
}
T 'protection: Spam Blocker' {
    Page 'Spam Blocker'; Check-W 'doa_settings' 'page_spamblocker/enabled' 1; Ok-Settings
    [void](E 'as Bot1 msg DOA-Tester Suite spam'); Start-Sleep -Milliseconds 500; [void](E 'as Bot1 msg DOA-Tester SUITE SPAM')
    Need (WaitDoa 'Blocked private message from Bot1: duplicate') 'the duplicate was not blocked'; Need (@(Doa 'Blocked private message').Count -eq 1) 'the first message was blocked too'
    [void](E 'topmenu Protection > Show Blocked Messages…'); [void](Win 'doa_settings'); Need ((V 'dialog doa_settings tree page_spamblocker/blocked') -match '\S') 'the blocked list is empty'
    Check-W 'doa_settings' 'page_spamblocker/enabled' 0; Ok-Settings
}
T 'protection: Recording Alert and microphone' {
    Place 'Room' 'Default Channel'; [void](E 'as Bot1 join Room'); [void](Until { In 'Bot1' 'Room' })
    Page 'Recording Alert'; Check-W 'doa_settings' 'page_recording/enabled' 1; Check-W 'doa_settings' 'page_recording/muteMic' 1; Ok-Settings
    [void](E 'as Bot1 record on'); Need (Until { (Prop 'DOA-Tester' 'client_input_muted') -eq '1' }) 'my microphone was not muted'; Need (WaitChat 'Bot1 is recording') 'no line in the chat'
    [void](E 'as Bot1 record off'); Need (Until { (Prop 'DOA-Tester' 'client_input_muted') -eq '0' }) 'my microphone stays muted'
    Page 'Recording Alert'; Check-W 'doa_settings' 'page_recording/muteMic' 0; Ok-Settings
}
T 'protection: Follow' {
    Place 'Room' 'Room'
    [void](E 'ctxmenu client Bot1 | Follow / Unfollow'); Need (WaitDoa 'Following Bot1') 'not following'
    [void](E 'as Bot1 join RoomB'); Need (Until { In 'DOA-Tester' 'RoomB' }) 'I did not follow'
    [void](E 'ctxmenu client Bot1 | Follow / Unfollow'); Need (WaitDoa 'Stopped following Bot1') 'still following'
    [void](E 'as Bot1 join Room'); Start-Sleep 2; Need (In 'DOA-Tester' 'RoomB') 'I followed after Unfollow'
}
T 'protection: Return to Last Channel' {
    GoTo 'DOA-Tester' 'RoomB'; [void](Until { In 'DOA-Tester' 'RoomB' }); GoTo 'DOA-Tester' 'Room'; [void](Until { In 'DOA-Tester' 'Room' })
    [void](E 'topmenu Protection > Return to Last Channel'); if (-not (Until { In 'DOA-Tester' 'RoomB' } 3)) { [void](E 'topmenu Return to Last Channel') }
    Need (Until { In 'DOA-Tester' 'RoomB' }) 'not back in the last channel'
}

T 'protection: a group made meanwhile is offered, a deleted one is not' {
    $sg = [regex]::Match((Q 'servergroupadd name=SuiteGroup'), 'sgid=(\d+)').Groups[1].Value; Need ([bool]$sg) 'could not add the group'; Start-Sleep 2
    Page 'Trusted List'; Need ((V 'dialog doa_settings dump') -match 'page_trusted') 'no page'
    $has = { ((& { [void](E 'topmenu Mass Actions > Move Server Group to My Channel…'); [void](Win 'doa_group_pick'); $r = E "dialog doa_group_pick set group SuiteGroup ($sg)"; CloseAll; $r }) -match '^OK') }
    CloseAll; Need (& $has) 'the new group is not offered'; [void](Q "servergroupdel sgid=$sg force=1"); Start-Sleep 2; Need (-not (& $has)) 'the deleted group is still offered'
}
T 'protection: rules of my own command /doa' {
    [void](E 'chat /doa Version'); Need (WaitChat 'DOA Plugin for TeamSpeak 3 v\d+\.\d+\.\d+') 'no version'
    [void](E 'chat /doa THEME Dark'); Need (WaitDoa 'Theme Dark applied') 'the theme did not change'; [void](E 'chat /doa theme normal'); Start-Sleep 1
    [void](E 'chat /doa help'); Need (WaitChat '/doa theme') 'the help does not list the theme command'
}

# ---------------------------------------------------------------- client and channel tools
T 'tools: server group by ID' {
    [void](E 'ctxmenu client Bot1 | Add/Remove Server Group by ID…'); Need (Win 'doa_group_id') 'no window'
    Set-W 'doa_group_id' 'id' '7'; Click-W 'doa_group_id' 'ok'
    Need (Until { (Prop 'Bot1' 'client_servergroups') -match '(^|,)7(,|$)' }) 'the group was not added'
    [void](E 'ctxmenu client Bot1 | Add/Remove Server Group by ID…'); [void](Win 'doa_group_id'); Set-W 'doa_group_id' 'id' '7'; Click-W 'doa_group_id' 'ok'
    Need (Until { (Prop 'Bot1' 'client_servergroups') -notmatch '(^|,)7(,|$)' }) 'the group was not removed'
}
T 'tools: copy name, description, unique ID' {
    $cid = Cid 'RoomB'; [void](Q "channeledit cid=$cid channel_description=suite\s[b]desc[\/b]"); Start-Sleep -Milliseconds 500
    [void](E 'ctxmenu channel RoomB | Copy Channel Name'); Need (Until { (V 'clipboard') -eq 'RoomB' }) 'channel name'
    [void](E 'ctxmenu channel RoomB | Copy Channel Description'); Need (Until { (V 'clipboard') -eq 'suite [b]desc[/b]' }) "channel description: $(V 'clipboard')"
    [void](E 'ctxmenu client Bot1 | Copy Unique ID'); $uid = (Client 'Bot1').uid; Need (Until { (V 'clipboard') -eq $uid }) 'unique ID'
}
T 'tools: offline message, also by unique ID' {
    $uid = (Client 'Bot2').uid
    [void](E 'ctxmenu client Bot2 | Send Offline Message…'); Need (Win 'doa_offline_message') 'no window'
    Set-W 'doa_offline_message' 'subject' 'suite om'; Set-W 'doa_offline_message' 'message' 'body'; Click-W 'doa_offline_message' 'send'; Need (Gone 'doa_offline_message') 'the window stays open'
    [void](E 'topmenu Tools > Send Offline Message by UID…'); Need (Win 'doa_offline_message') 'no window (by UID)'
    Set-W 'doa_offline_message' 'uid' 'not a uid'; Set-W 'doa_offline_message' 'message' 'body'; Need ((E 'dialog doa_offline_message click send') -match '^FAIL') 'a wrong unique ID can be sent'
    Set-W 'doa_offline_message' 'uid' $uid; Click-W 'doa_offline_message' 'send'; Need (Gone 'doa_offline_message') 'the window stays open (by UID)'
}
T 'tools: Find Client, Nickname History, Client Notes' {
    Place 'Room' 'RoomB'
    [void](E 'as Bot3 nick ŞükrüSuite'); [void](Until { Client 'ŞükrüSuite' })
    [void](E 'topmenu Tools > Find Client…'); Need (Win 'doa_find_client') 'no window'
    Set-W 'doa_find_client' 'query' 'ŞÜKRÜSUITE'; Need (Until { (V 'dialog doa_find_client tree results') -match 'ŞükrüSuite' }) "not found: $(V 'dialog doa_find_client get status')"
    [void](E 'dialog doa_find_client dblclick results ŞükrüSuite'); Need (Until { In 'DOA-Tester' 'RoomB' }) 'the double click did not take me there'
    CloseAll; [void](E 'as ŞükrüSuite nick Bot3'); [void](Until { Client 'Bot3' }); Start-Sleep 6  # (the client database is written every 5 s)
    [void](E 'topmenu Tools > Find Client…'); [void](Win 'doa_find_client'); Set-W 'doa_find_client' 'query' 'şükrüsuite'; Need (Until { (V 'dialog doa_find_client tree results') -match 'Online \(1\).*Bot3' }) "an online client is not found by an earlier name: $(V 'dialog doa_find_client tree results')"; CloseAll
    [void](E 'ctxmenu client Bot3 | Nickname History…'); Need (Win 'doa_nickname_history') 'no history window'
    $h = V 'dialog doa_nickname_history tree names'; Need ($h -match 'Bot3' -and $h -match 'ŞükrüSuite') "history: $h"; CloseAll
    [void](E 'ctxmenu client Bot3 | Client Notes…'); Need (Win 'doa_client_notes') 'no notes window'
    Set-W 'doa_client_notes' 'note' 'suite note'; Set-W 'doa_client_notes' 'tags' 'one, two'; Click-W 'doa_client_notes' 'save'; Need (Gone 'doa_client_notes') 'notes window stays open'
    $i = V 'doainfo client Bot3'; Need ($i -match 'Note: suite note' -and $i -match 'Tags: one, two') "info panel: $i"
    [void](E 'ctxmenu client Bot3 | Client Notes…'); [void](Win 'doa_client_notes'); Set-W 'doa_client_notes' 'note' ''; Set-W 'doa_client_notes' 'tags' ''; Click-W 'doa_client_notes' 'save'
}
T 'tools: Extra Info' {
    $c = V 'doainfo client Bot1'; Need ($c -match 'Client ID: \d+' -and $c -match 'Unique ID: \S+=' -and $c -match 'Server groups: ') "client: $c"
    $h = V 'doainfo channel RoomB'; Need ($h -match 'Channel ID: \d+' -and $h -match 'Codec: ' -and $h -match 'Type: permanent|Type: semi-permanent') "channel: $h"
    [void](V "doainfo server x"); $s = V 'doainfo server x'; if ($s -notmatch 'Uptime') { $n = [regex]::Match((Q 'serverinfo'), 'virtualserver_name=(\S+)').Groups[1].Value.Replace('\s', ' '); $s = V "doainfo server $n" }
    Need ($s -match 'Uptime: \d' -and $s -match 'Clients: \d+ / \d+') "server: $s"
    Page 'Extra Info'; Check-W 'doa_settings' 'page_extrainfo/client.uid' 0; Ok-Settings
    Need ((V 'doainfo client Bot1') -notmatch 'Unique ID') 'a switched-off line is still shown'
    Page 'Extra Info'; Check-W 'doa_settings' 'page_extrainfo/client.uid' 1; Ok-Settings
}
T 'tools: Extra Info raw variables hold no secrets' {
    Page 'Extra Info'; Check-W 'doa_settings' 'page_extrainfo/raw' 1; Ok-Settings
    $n = [regex]::Match((Q 'serverinfo'), 'virtualserver_name=(\S+)').Groups[1].Value.Replace('\s', ' '); [void](V "doainfo server $n"); Start-Sleep 1; $s = V "doainfo server $n"
    Need ($s -match 'VIRTUALSERVER_ANTIFLOOD_POINTS_NEEDED_COMMAND_BLOCK' -and $s -match 'VIRTUALSERVER_FLAG_PASSWORD') 'server variables are missing'; Need ($s -notmatch 'AUTOGENERATED_PRIVILEGEKEY|VIRTUALSERVER_PASSWORD') 'a secret is shown'
    Need ((V 'doainfo channel RoomB') -match 'CHANNEL_ORDER' -and (V 'doainfo client Bot1') -match 'CLIENT_NICKNAME') 'channel or client variables are missing'
    Page 'Extra Info'; Check-W 'doa_settings' 'page_extrainfo/raw' 0; Ok-Settings
}
T 'tools: the address of a server reached by name' {
    $sch = V 'connect localhost SuiteName foreign'; [void](Until { Client 'SuiteName' }); Start-Sleep 3
    $f = Join-Path $E2EDataDir 'connection_history.json'; Need (Until { (Test-Path $f) -and (Get-Content $f -Raw) -match '127\.0\.0\.1' }) "no resolved address: $(Get-Content $f -Raw -ErrorAction SilentlyContinue)"; [void](E "disconnect $sch"); Up
}
T 'tools: Event Log' {
    Place 'Room' 'Default Channel'; [void](E 'topmenu Tools > Event Log…'); Need (Win 'doa_event_log') 'no window'
    [void](E 'as Bot2 join RoomB'); [void](E 'as Bot1 poke DOA-Tester suite evlog')
    Need (Until { [int]([regex]::Matches((V 'dialog doa_event_log tree events'), '\[\d\]').Count) -ge 2 }) 'no rows appeared'
    Check-W 'doa_event_log' 'pause' 1; $n = [regex]::Matches((V 'dialog doa_event_log tree events'), '\[\d\]').Count
    [void](E 'as Bot2 join Room'); Start-Sleep 1; Need ([regex]::Matches((V 'dialog doa_event_log tree events'), '\[\d\]').Count -eq $n) 'rows appear while paused'
    Check-W 'doa_event_log' 'pause' 0; Need (Until { [regex]::Matches((V 'dialog doa_event_log tree events'), '\[\d\]').Count -gt $n }) 'the held rows never came'
    Click-W 'doa_event_log' 'clear'
}
T 'tools: Connection History' {
    [void](E 'topmenu Tools > Connection History…'); Need (Win 'doa_connection_history') 'no window'; Need ((V 'dialog doa_connection_history tree history') -match '\S') 'the history is empty'
}
T 'tools: Query Console' {
    $pw = (Get-Content (Join-Path $RepoRoot '.local\test-server\serveradmin.txt') -Raw).Trim()
    [void](E 'topmenu Tools > Query Console…'); Need (Win 'doa_query_console') 'no window'
    Set-W 'doa_query_console' 'host' '127.0.0.1'; Set-W 'doa_query_console' 'queryPort' '10011'; Set-W 'doa_query_console' 'login' 'serveradmin'; Set-W 'doa_query_console' 'password' $pw
    Click-W 'doa_query_console' 'connect'; Need (Until { (V 'dialog doa_query_console get output') -match '> use port=\d+.*ok' }) "connect: $(V 'dialog doa_query_console get output')"
    Set-W 'doa_query_console' 'command' 'whoami'; Click-W 'doa_query_console' 'send'; Need (Until { (V 'dialog doa_query_console get output') -match 'client_login_name' }) 'no answer to whoami'
    Need ((V 'dialog doa_query_console get output') -notmatch [regex]::Escape($pw)) 'the password is shown'
    Click-W 'doa_query_console' 'connect'
}
T 'tools: Ban List Manager' {
    [void](Q 'bandelall'); [void](E 'topmenu Tools > Ban List Manager…'); Need (Win 'doa_ban_manager') 'no window'
    Click-W 'doa_ban_manager' 'add'; Need (Win 'doa_ban_add') 'no Add dialog'; Set-W 'doa_ban_add' 'name' 'SuiteBan'; Set-W 'doa_ban_add' 'reason' 'first'; Set-W 'doa_ban_add' 'duration' '7 days'; Click-W 'doa_ban_add' 'ok'
    Need (Until { (Q 'banlist') -match 'name=SuiteBan.*duration=604800 .*reason=first' }) "not added: $(Q 'banlist')"
    Start-Sleep 12  # so the time that passed is visible in what is left
    Click-W 'doa_ban_manager' 'refresh'; Need (Until { (V 'dialog doa_ban_manager tree bans') -match '\d+\[' }) 'the list is empty'
    $id = [regex]::Match((V 'dialog doa_ban_manager tree bans'), '^(\d+)').Groups[1].Value; Set-W 'doa_ban_manager' 'bans' $id
    Click-W 'doa_ban_manager' 'edit'; Need (Win 'doa_ban_add') 'no Edit dialog'; Set-W 'doa_ban_add' 'reason' 'second'; Click-W 'doa_ban_add' 'ok'
    Need (Until { (Q 'banlist') -match 'reason=second' -and (Q 'banlist') -notmatch 'reason=first' }) "not edited: $(Q 'banlist')"
    $d = [int64][regex]::Match((Q 'banlist'), 'duration=(\d+)').Groups[1].Value; Need ($d -le 604800 - 10 -and $d -ge 604800 - 60) "the time left was counted wrongly: $d of 604800"
    Need (Until { (V 'dialog doa_ban_manager tree bans') -match '\d+\[' }) 'the list is empty after Edit'; $id = [regex]::Match((V 'dialog doa_ban_manager tree bans'), '^(\d+)').Groups[1].Value; Set-W 'doa_ban_manager' 'bans' $id
    Click-W 'doa_ban_manager' 'remove'; Need (Yes) 'deleting does not ask'; Need (Until { (Q 'banlist') -notmatch 'SuiteBan' }) 'not deleted'
}
T 'tools: a ban edited just before its window is closed' {
    [void](Q 'bandelall'); [void](Q 'banadd name=SuiteQuick time=86400 banreason=first'); [void](E 'topmenu Tools > Ban List Manager…'); [void](Win 'doa_ban_manager')
    Need (Until { (V 'dialog doa_ban_manager tree bans') -match '\d+\[' }) 'the list is empty'; $id = [regex]::Match((V 'dialog doa_ban_manager tree bans'), '^(\d+)').Groups[1].Value; Set-W 'doa_ban_manager' 'bans' $id
    Click-W 'doa_ban_manager' 'edit'; [void](Win 'doa_ban_add'); Set-W 'doa_ban_add' 'reason' 'second'; Set-W 'doa_ban_add' 'duration' '1 hour'; Click-W 'doa_ban_add' 'ok'; [void](E 'dialog doa_ban_manager close')
    Need (Until { $b = Q 'banlist'; $b -match 'reason=second' -and $b -notmatch 'reason=first' }) "not exactly the changed ban is left: $(Q 'banlist')"; [void](Q 'bandelall')
}
T 'tools: Chat Log' {
    $word = "suite$(Get-Random -Maximum 99999)"; Place 'Room' 'Room'
    [void](E "as Bot1 chanmsg İstanbul'da $word"); Start-Sleep 4
    [void](E 'topmenu Tools > Chat Log…'); Need (Win 'doa_chat_log') 'no window'
    Set-W 'doa_chat_log' 'search' $word.Substring(2); Need (Until { (V 'dialog doa_chat_log get status') -match '^1 message' }) "inside a word: $(V 'dialog doa_chat_log get status')"
    Set-W 'doa_chat_log' 'search' 'ISTANBUL'; Need (Until { (V 'dialog doa_chat_log get status') -match '^[1-9]' }) 'Turkish i/I'
    $f = Join-Path $RepoRoot '.local\e2e ihraç.txt'; Remove-Item $f -ErrorAction SilentlyContinue
    Set-W 'doa_chat_log' 'exportPath' $f; Click-W 'doa_chat_log' 'exportTxt'; if (Win 'doa_question' 1) { Click-W 'doa_question' 'yes' }
    Need (Until { (Test-Path $f) -and (Get-Content $f -Raw) -match $word }) 'the export lacks the message'; Remove-Item $f -ErrorAction SilentlyContinue
}

# ---------------------------------------------------------------- my status, friends, waiting
T 'status: Away, Back and Auto Reply' {
    Place 'Room' 'Default Channel'
    Page 'Away and Auto Reply'; Set-W 'doa_settings' 'page_away/message' 'suite away'; Check-W 'doa_settings' 'page_away/muteMic' 1; Check-W 'doa_settings' 'page_away/replyEnabled' 1; Set-W 'doa_settings' 'page_away/awayText' 'suite reply {nickname}'; Ok-Settings
    [void](E 'topmenu Set Away / Back'); Need (Until { (Prop 'DOA-Tester' 'client_away') -eq '1' }) 'not away'
    Need ((Prop 'DOA-Tester' 'client_away_message') -eq 'suite\saway') "message: $(Prop 'DOA-Tester' 'client_away_message')"; Need ((Prop 'DOA-Tester' 'client_input_muted') -eq '1') 'microphone not muted'
    [void](E 'as Bot1 msg DOA-Tester hi'); Need (WaitEv 'TEXT mode=1 to=Bot1 .*msg=suite reply Bot1') 'no auto reply'
    [void](E 'topmenu Set Away / Back'); Need (Until { (Prop 'DOA-Tester' 'client_away') -eq '0' -and (Prop 'DOA-Tester' 'client_input_muted') -eq '0' }) 'not back, or the microphone stays muted'
    Page 'Away and Auto Reply'; Check-W 'doa_settings' 'page_away/replyEnabled' 0; Ok-Settings
}
T 'status: Auto Away after idling' {
    Page 'Away and Auto Reply'; Set-W 'doa_settings' 'page_away/idleMinutes' '5'; Check-W 'doa_settings' 'page_away/autoAway' 1; Ok-Settings
    [void](E 'idle 0'); Start-Sleep 6; Need ((Prop 'DOA-Tester' 'client_away') -eq '0') 'away although not idle'
    [void](E 'idle 400'); Need (Until { (Prop 'DOA-Tester' 'client_away') -eq '1' } 15) 'not away after 400 s'
    [void](E 'idle 0'); Need (Until { (Prop 'DOA-Tester' 'client_away') -eq '0' } 15) 'not back when active again'
    Page 'Away and Auto Reply'; Check-W 'doa_settings' 'page_away/autoAway' 0; Ok-Settings; [void](E 'idle off')
}
T 'status: Friends' {
    Page 'Friend Notifier'; Check-W 'doa_settings' 'page_friends/notifyLeave' 1; Ok-Settings
    [void](E 'ctxmenu client Bot3 | Add to / Remove from Friends'); Start-Sleep -Milliseconds 500
    [void](Q "clientkick clid=$(Clid 'Bot3') reasonid=5 reasonmsg=suite"); Need (WaitChat 'Friend Bot3 .*(left|offline)') "no note when the friend left: $(V 'chattext 3')"
    ChatMark; Up; Need (WaitChat 'Friend Bot3 .*(joined|online|came)') "no note when the friend came: $(V 'chattext 3')"
    [void](E 'ctxmenu client Bot3 | Add to / Remove from Friends'); Page 'Friend Notifier'; Need ((V 'dialog doa_settings tree page_friends/friends') -notmatch 'Bot3') 'still a friend'
}
T 'status: Join When Free' {
    $r = E 'mkchannel SuiteFull'; Need ($r -match '^OK') $r; $cid = Cid 'SuiteFull'; [void](Q "channeledit cid=$cid channel_maxclients=1 channel_flag_maxclients_unlimited=0")
    Place 'Room' 'Default Channel'; [void](E 'as Bot1 join SuiteFull'); [void](Until { In 'Bot1' 'SuiteFull' })
    [void](E 'ctxmenu channel SuiteFull | Join When Free…'); Need (Win 'doa_join_when_free') 'no window'; Click-W 'doa_join_when_free' 'ok'
    Start-Sleep 2; Need (In 'DOA-Tester' 'Room') 'joined a full channel?'
    [void](E 'as Bot1 join Default Channel'); Need (Until { In 'DOA-Tester' 'SuiteFull' } 15) 'not joined when a place was free'
    Place 'Room' 'Default Channel'; [void](E 'ctxmenu channel SuiteLock | Join When Free…'); Need (Win 'doa_join_when_free') 'no window (password)'; Click-W 'doa_join_when_free' 'ok'
    Need (Win 'doa_password') 'no password question'; Set-W 'doa_password' 'password' 'abc'; Click-W 'doa_password' 'ok'; Need (Until { In 'DOA-Tester' 'SuiteLock' } 15) 'not joined with the password'
    Place 'Room' 'Default Channel'
}
T 'status: Kick Old Self asks' {
    Page 'General'; Set-W 'doa_settings' 'page_general/kickOldSelfMode' 'Ask first'; Ok-Settings
    $ghost = V 'connect 127.0.0.1 SuiteGhost foreign'; [void](Until { Client 'SuiteGhost' }); $new = V 'connect 127.0.0.1 SuiteNew'
    Need (Win 'doa_question' 12) 'no question'; Click-W 'doa_question' 'yes'; Need (WaitDoa 'Kicked my old connection SuiteGhost') 'the ghost stays'
    [void](E "disconnect $new"); [void](E "disconnect $ghost"); Page 'General'; Set-W 'doa_settings' 'page_general/kickOldSelfMode' 'Off'; Ok-Settings; Up
}

# ---------------------------------------------------------------- channel backup, themes, settings window
T 'backup: a deleted channel comes back' {
    $r = E 'mkchannel SuiteParent'; $r = E 'mkchannel SuiteChild parent=SuiteParent'; Need ($r -match '^OK') $r
    $cid = Cid 'SuiteChild'; [void](Q "channeledit cid=$cid channel_topic=suite\stopic channel_banner_gfx_url=https:\/\/example.org\/b.png channel_banner_mode=1"); [void](Q "channeladdperm cid=$cid permsid=i_channel_needed_join_power permvalue=42"); Start-Sleep 1
    foreach ($c in 'SuiteParent', 'SuiteChild') { [void](E "ctxmenu channel $c | Backup This Channel Now"); Start-Sleep 2 }
    [void](Q "channeldelete cid=$(Cid 'SuiteParent') force=1"); Need (WaitDoa 'Kept a copy of deleted channel SuiteParent') 'no copy was kept'
    [void](E 'topmenu Tools > Recreate Deleted Channels…'); Need (Win 'doa_recreate_channels') 'no window'
    $row = [regex]::Match((V 'dialog doa_recreate_channels tree channels'), '(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d)').Groups[1].Value; Set-W 'doa_recreate_channels' 'channels' $row; Click-W 'doa_recreate_channels' 'recreate'
    Need (WaitDoa 'Recreated channel SuiteChild' 25) 'the sub-channel was not recreated'
    Need (Until { (V 'dialog doa_recreate_channels get status') -notmatch 'Recreating' } 20) 'the window stays on "Recreating…"'
    $p = Cid 'SuiteParent'; $n = Cid 'SuiteChild'; $i = Q "channelinfo cid=$n"
    Need ($i -match "(^| )pid=$p " -and $i -match 'channel_topic=suite\\stopic' -and $i -match 'channel_banner_mode=1') "wrong settings: $i"
    Need (Until { (Q "channelpermlist cid=$n -permsid") -match 'permsid=i_channel_needed_join_power permvalue=42' }) 'the permission is missing'
    [void](Q "channeldelete cid=$p force=1")
}
T 'themes: Dark, Black, Normal, and a preview that is cancelled' {
    $tabs = V 'tabbars'; Need ($tabs -match 'QTabBar|ImprovedTabBar') "no tab bars: $tabs"
    foreach ($n in 'Dark', 'Black', 'Normal') { $script:t0 = Get-Date; Page 'Themes'; Set-W 'doa_settings' 'page_themes/presets' "$n (built-in)"; Ok-Settings; if ($n -ne 'Normal') { Need (WaitDoa "Theme $n applied") "$n was not applied" } }
    $file = Join-Path $E2EDataDir 'global.json'; Need (Until { ((Get-Content $file -Raw | ConvertFrom-Json).themes.active) -eq 'normal' }) 'Normal was not saved'
    Need (Until { (V 'tabbars') -eq $tabs } 5) "the tabs do not look as before: $(V 'tabbars') instead of $tabs"
    $script:t0 = Get-Date; Page 'Themes'; Set-W 'doa_settings' 'page_themes/presets' 'Dark (built-in)'; Need (WaitDoa 'Theme Dark applied') 'no preview'; Click-W 'doa_settings' 'cancel'; [void](Gone 'doa_settings')
    Need (((Get-Content $file -Raw | ConvertFrom-Json).themes.active) -eq 'normal') 'a cancelled preview was saved'
}
T 'themes: the info panel shows the channel, client or server that is selected' {
    [void](Q "channeledit cid=$(Cid 'Room') channel_description=suite\sdescription"); [void](Q "clientedit clid=$(Clid 'Bot2') client_description=suite\sperson"); Start-Sleep 1
    $first = ''; $server = [regex]::Match((Q 'serverinfo'), 'virtualserver_name=(\S+)').Groups[1].Value.Replace('\s', ' ')
    foreach ($theme in 'normal', 'dark', 'black', 'normal') {
        [void](E "chat /doa theme $theme"); Start-Sleep -Milliseconds 700
        foreach ($i in @('channel Room', 'suite description'), @('client Bot2', 'suite person'), @("server $server", [regex]::Escape($server))) {
            [void](E 'treeclick client Bot1'); Need (Until { (V 'infotext') -match '^\W*Bot1 ' } 5) "$theme, Bot1: '$(V 'infotext')'"  # (what an earlier theme left there does not count)
            [void](E "treeclick $($i[0])"); Need (Until { (V 'infotext') -match "$($i[1]).*DOA Plugin Extra Info|DOA Plugin Extra Info.*$($i[1])" } 5) "$theme, $($i[0]): '$(V 'infotext')'"
            if ($i[0] -eq 'channel Room') { $text = V 'infotext'; if (-not $first) { $first = $text }; Need ($text -eq $first) "$theme changes the text: '$text' instead of '$first'" }  # (a client's has the time online)
        }
    }
}
T 'settings: every page opens, Cancel keeps nothing' {
    $pages = [regex]::Matches((& { Page 'General'; V 'dialog doa_settings tree pages' }), '([^;\[]+)\[0\]') | ForEach-Object { $_.Groups[1].Value.Trim() }
    Need (@($pages).Count -ge 13) "pages: $($pages -join ', ')"
    foreach ($p in $pages) { $r = E "dialog doa_settings set pages $p"; Need ($r -match '^OK' -or ($r -match 'list item disabled' -and $p -in 'Protection', 'Notifications', 'Status', 'Tools', 'Appearance')) "${p}: $r" }  # (those are headings)
    Set-W 'doa_settings' 'pages' 'Anti Move'; Check-W 'doa_settings' 'page_antimove/enabled' 1; Click-W 'doa_settings' 'cancel'; [void](Gone 'doa_settings')
    Page 'Anti Move'; Need ((V 'dialog doa_settings get page_antimove/enabled') -eq '0') 'Cancel kept the change'
}
T 'settings: a look for a new version' {
    # answers like GitHub: a newer version, then an old one
    $web = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0); $web.Start()
    $job = Start-ThreadJob {
        $listener = $using:web
        foreach ($tag in 'v99.0.0', 'v0.0.1') {
            $client = $listener.AcceptTcpClient(); $stream = $client.GetStream()
            [void]$stream.Read([byte[]]::new(8192), 0, 8192)
            $body = "{`"tag_name`":`"$tag`",`"body`":`"### Added\n\n- **Something** new\n- [A page](https://example.org)\n\n## Install\n\nBy hand.`"}"
            $stream.Write([Text.Encoding]::ASCII.GetBytes("HTTP/1.1 200 OK`r`nContent-Length: $($body.Length)`r`nConnection: close`r`n`r`n$body")); $client.Close()
        }
    }
    try {
        $r = E "updates http://127.0.0.1:$($web.LocalEndpoint.Port)/latest"; Need ($r -match '^OK') "updates: $r"
        Page 'General'
        Click-W 'doa_settings' 'page_general/checkNow'
        Need (Win 'doa_update') 'no window about the newer version'; Need ((V 'dialog doa_settings get page_general/updateAnswer') -match '99\.0\.0 is available') 'the page does not say it'
        $new = V 'dialog doa_update get notes'; Need ($new -match 'Something new' -and $new -notmatch 'By hand') "what is new: '$new'"
        [void](E 'dialog doa_update shot update_window')
        Need ((V 'dialog doa_update get install') -match 'Open Download Page') 'a release without a package can be installed'; Click-W 'doa_update' 'skip'; [void](Gone 'doa_update')
        Need ((Get-Content (Join-Path $E2EDataDir 'global.json') -Raw | ConvertFrom-Json).updates.skipped -eq '99.0.0') 'not remembered as skipped'
        Click-W 'doa_settings' 'page_general/checkNow'
        Need (Until { (V 'dialog doa_settings get page_general/updateAnswer') -match 'is the newest version' }) 'an older one is not offered'
    } finally { [void](E 'updates off'); $web.Stop(); Remove-Job $job -Force }
}
T 'settings: a link that has moved is asked about' {
    # answers like yamakoglu.com/r/ (the links have moved) and, at /latest, like GitHub
    $web = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0); $web.Start()
    $now = [hashtable]::Synchronized(@{ updates = 'https://api.github.com/repos/new/name/releases/latest' })
    $job = Start-ThreadJob {
        $listener = $using:web; $now = $using:now
        while ($true) {
            $client = $listener.AcceptTcpClient(); $stream = $client.GetStream(); $buffer = [byte[]]::new(8192)
            $asked = [Text.Encoding]::ASCII.GetString($buffer, 0, $stream.Read($buffer, 0, 8192))
            $head, $body = if ($asked -match '^GET /latest') { '200 OK', '{"tag_name":"v99.0.0"}' }
                elseif ($asked -match '^GET /r/doa-plugin-updates') { "302 Found`r`nLocation: $($now.updates)", '' }
                else { "302 Found`r`nLocation: https://example.org/new/place", '' }
            $stream.Write([Text.Encoding]::ASCII.GetBytes("HTTP/1.1 $head`r`nContent-Length: $($body.Length)`r`nConnection: close`r`n`r`n$body")); $client.Close()
        }
    }
    try {
        $at = "http://127.0.0.1:$($web.LocalEndpoint.Port)"; [void](E "links $at/r/"); [void](E "updates $at/latest")
        Page 'General'; Click-W 'doa_settings' 'page_general/sourceCode'; Need (Win 'doa_link_moved') 'no question about the new address'
        $w = (V 'dialog doa_link_moved get expected') + (V 'dialog doa_link_moved get offered'); Need ($w -match 'https://github\.com/huseyinymk/doa-plugin-for-teamspeak-3' -and $w -match 'https://example\.org/new/place') "window: $w"
        [void](E 'dialog doa_link_moved shot link_moved')
        Click-W 'doa_link_moved' 'more'; Need (Win 'doa_info') 'More info shows nothing'; [void](E 'dialog doa_info shot link_moved_why'); [void](E 'dialog doa_info accept'); [void](Gone 'doa_info')
        Click-W 'doa_link_moved' 'cancel'; Need (Gone 'doa_link_moved') 'Cancel does not close it'
        Click-W 'doa_settings' 'page_general/checkNow'; Need (Win 'doa_link_moved') 'the version check does not ask'
        Click-W 'doa_link_moved' 'confirm'; Need (Win 'doa_update') 'the confirmed address is not used'; Click-W 'doa_update' 'later'; [void](Gone 'doa_update')
        Click-W 'doa_settings' 'page_general/checkNow'; Need (Win 'doa_update') 'no answer the second time'; Need (Gone 'doa_link_moved') 'asked again about a confirmed address'; Click-W 'doa_update' 'later'; [void](Gone 'doa_update')
        $kept = (Get-Content (Join-Path $E2EDataDir 'global.json') -Raw | ConvertFrom-Json).links.'doa-plugin-updates'.confirmed
        Need ($kept -eq 'https://api.github.com/repos/new/name/releases/latest') "kept: $kept"
        $now.updates = 'https://api.github.com/repos/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest'  # back where it was: used without a question
        Click-W 'doa_settings' 'page_general/checkNow'; Need (Win 'doa_update') 'asked about the address it knows'; Click-W 'doa_update' 'later'; [void](Gone 'doa_update')
        Need (-not (Get-Content (Join-Path $E2EDataDir 'global.json') -Raw | ConvertFrom-Json).links.'doa-plugin-updates'.confirmed) 'the confirmed address is still used'
    } finally { [void](E 'links off'); [void](E 'updates off'); $web.Stop(); Remove-Job $job -Force }
}
T 'settings: English context menus' {
    Page 'Away and Auto Reply'; $m = V 'dialog doa_settings ctxtexts page_away/message'; Need ($m -match '&Undo' -and $m -match '&Paste' -and $m -notmatch 'Geri|Yap|Kopyala') "menu: $m"
}

T 'settings: another language, at once in windows and menus' {
    Page 'General'; Set-W 'doa_settings' 'page_general/language' 'Türkçe'; Click-W 'doa_settings' 'apply'
    Need (Until { (V 'windows') -match "title='DOA Plugin Ayarları'" }) "the open window stayed in English: $(V 'windows')"
    Set-W 'doa_settings' 'pages' 'Taşıma Koruması'; [void](E 'dialog doa_settings close'); [void](Gone 'doa_settings')
    $m = V 'menudump channel Room'; Need ($m -match 'Kanala Giriş Koruması…' -and $m -notmatch 'Anti Channel Join') "channel menu: $m"
    $m = V 'menudump client Bot1'; Need ($m -match 'Benzersiz ID''yi Kopyala' -and $m -notmatch 'Copy Unique ID') "client menu: $m"
    [void](E 'ctxmenu channel Room | Anti Channel Join…'); Need (Win 'doa_settings') 'a translated menu item does nothing'; [void](E 'dialog doa_settings close'); [void](Gone 'doa_settings')
    Need ((Get-Content (Join-Path $E2EDataDir 'global.json') -Raw | ConvertFrom-Json).general.language -eq 'tr') 'the language is not saved'
    Page 'Genel'; Set-W 'doa_settings' 'page_general/language' 'English'; Ok-Settings
    $m = V 'menudump client Bot1'; Need ($m -match 'Copy Unique ID') "the menu stayed in Turkish: $m"
}

# ---------------------------------------------------------------- the whole plugin
T 'plugin: the logo in TeamSpeak''s add-on list, also after a reload there' {
    $logo = { (V 'dialog OptionsDialog dump') -match 'doa_logo:QLabel( |$)' }  # "(hidden)" does not count
    [void](E 'tsmenu Tools > Options'); [void](Win 'OptionsDialog'); [void](E 'dialog OptionsDialog set ContentsWidget Addons'); Start-Sleep 1; [void](E 'dialog OptionsDialog click Plugins')
    Need (Until $logo) 'no logo'; $script:t0 = Get-Date
    [void](E 'dialog OptionsDialog clickby <b>DOA Plugin for TeamSpeak 3</b> | Reload' 30); Need (WaitDoa 'DOA Plugin for TeamSpeak 3 v\S+ started' 20) 'not started again'; Need (Until $logo) 'no logo after the reload'
    [void](E 'dialog OptionsDialog close')
}
T 'plugin: the Settings button in TeamSpeak''s add-on list' {
    [void](E 'tsmenu Tools > Options'); [void](Win 'OptionsDialog'); [void](E 'dialog OptionsDialog set ContentsWidget Addons'); Start-Sleep 1; [void](E 'dialog OptionsDialog click Plugins'); Start-Sleep 1
    $r = E 'dialog OptionsDialog clickby <b>DOA Plugin for TeamSpeak 3</b> | Settings'; Need ($r -match '^OK') $r; Need (Win 'doa_settings') 'no settings window'
    Need ((V 'dialog doa_settings get page_general/about') -match 'GNU GPL 3\.0') 'the General page has no About'; [void](E 'dialog doa_settings close'); [void](E 'dialog OptionsDialog close')
}
T 'plugin: reload while its windows are open' {
    foreach ($w in 'Event Log…', 'Ban List Manager…', 'Chat Log…', 'Find Client…') { [void](E "topmenu Tools > $w") }; [void](E 'topmenu General Options…'); Start-Sleep 1
    [void](E 'tsmenu Tools > Options'); [void](Win 'OptionsDialog'); [void](E 'dialog OptionsDialog set ContentsWidget Addons'); Start-Sleep 1; [void](E 'dialog OptionsDialog click Plugins'); Start-Sleep 1
    $r = E 'dialog OptionsDialog clickby <b>DOA Plugin for TeamSpeak 3</b> | Reload' 30; Need ($r -match '^OK') $r
    Need (WaitDoa 'DOA Plugin for TeamSpeak 3 v\S+ started' 20) 'not started again'; Start-Sleep 3; [void](E 'dialog OptionsDialog close')
    Need ((V 'windows') -notmatch 'doa_') 'windows are left over'; Need ((E 'topmenu General Options…') -match '^OK' -and (Win 'doa_settings')) 'the menu does not work after the reload'
}
T 'plugin: a reload announces no recorder again' {
    Place 'Room' 'Default Channel'; [void](E 'as Bot1 join Room'); [void](Until { In 'Bot1' 'Room' }); Page 'Recording Alert'; Check-W 'doa_settings' 'page_recording/enabled' 1; Check-W 'doa_settings' 'page_recording/muteMic' 1; Ok-Settings
    [void](E 'as Bot1 record on'); Need (WaitChat 'Bot1 is recording') 'not announced at first'; Start-Sleep 1; ChatMark; $script:t0 = Get-Date
    [void](E 'tsmenu Tools > Options'); [void](Win 'OptionsDialog'); [void](E 'dialog OptionsDialog set ContentsWidget Addons'); Start-Sleep 1; [void](E 'dialog OptionsDialog click Plugins'); Start-Sleep 1
    [void](E 'dialog OptionsDialog clickby <b>DOA Plugin for TeamSpeak 3</b> | Reload' 30); Need (WaitDoa 'DOA Plugin for TeamSpeak 3 v\S+ started' 20) 'not started again'; Start-Sleep 5; [void](E 'dialog OptionsDialog close')
    Need (-not (Chat 'Bot1 is recording')) 'announced again after the reload'; Need ((Prop 'DOA-Tester' 'client_input_muted') -eq '1') 'the microphone is open although someone records'
    [void](E 'as Bot1 record off'); Need (Until { (Prop 'DOA-Tester' 'client_input_muted') -eq '0' }) 'the microphone stays muted'; Page 'Recording Alert'; Check-W 'doa_settings' 'page_recording/muteMic' 0; Ok-Settings
}
T 'plugin: Delete All Channels waits for its turn' {
    Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 1; Set-W 'doa_settings' 'page_general/floodInterval' '3000'; Ok-Settings
    Run-Picker 'topmenu Mass Actions > Poke All Clients…' @{ message = 'suite busy' }; [void](E 'topmenu Mass Actions > Delete All Channels…'); Need (WaitChat 'still running|already running') 'no note'; Need (-not (Win 'doa_confirm_typed' 1)) 'it asks although it cannot run'
    [void](E 'topmenu Mass Actions > Cancel Running Action'); Page 'General'; Check-W 'doa_settings' 'page_general/floodProtection' 0; Ok-Settings
}
T 'plugin: Delete All Channels, then undo' {
    # a rule on RoomB that moves intruders to Room, and the settings window left open on it: both must follow the new channels
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 1; Set-W 'doa_settings' 'page_antichanneljoin/guardAction' 'Move to chosen channel'; Set-W 'doa_settings' 'page_antichanneljoin/guardTarget' 'Room'; Click-W 'doa_settings' 'apply'
    $before = [regex]::Matches((Q 'channellist'), 'cid=').Count; Place 'Default Channel' 'Default Channel'
    [void](E 'topmenu Mass Actions > Delete All Channels…'); Need (Win 'doa_confirm_typed') 'no confirmation'; Need ((E 'dialog doa_confirm_typed click ok') -match '^FAIL') 'it runs without the typed word'
    Set-W 'doa_confirm_typed' 'word' 'DELETE'; Click-W 'doa_confirm_typed' 'ok'
    Need (Until { [regex]::Matches((Q 'channellist'), 'cid=').Count -eq 1 } 150) "left: $([regex]::Matches((Q 'channellist'), 'cid=').Count)"
    Start-Sleep 2; [void](E 'topmenu Mass Actions > Undo Delete All Channels'); [void](Yes)
    $pw = Until { (E 'dialog doa_password exists') -match '^OK' } 5; while ($pw) { [void](E 'dialog doa_password set password abc'); [void](E 'dialog doa_password click ok'); Start-Sleep 1; $pw = (E 'dialog doa_password exists') -match '^OK' }
    Need (Until { [regex]::Matches((Q 'channellist'), 'cid=').Count -ge $before } 240) "back: $([regex]::Matches((Q 'channellist'), 'cid=').Count) of $before"
    Start-Sleep 3; Click-W 'doa_settings' 'ok'; [void](Gone 'doa_settings'); Start-Sleep 2; $room = Cid 'Room'; $roomB = Cid 'RoomB'
    $rules = Get-ChildItem (Join-Path $E2EDataDir 'servers') -Filter '*.json' | Where-Object Name -NotLike '*.channels.json' | ForEach-Object { (Get-Content $_.FullName -Raw | ConvertFrom-Json).antiChannelJoin.rules } | Select-Object -First 1
    Need ([string]$rules.$roomB.targetChannel -eq $room -and $rules.$roomB.enabled) "the rule did not follow: RoomB=$roomB Room=$room rules=$($rules | ConvertTo-Json -Depth 5 -Compress)"
    [void](E 'as Bot1 join RoomB'); Need (Until { In 'Bot1' 'Room' }) 'the recreated rule does not work'
    [void](E 'ctxmenu channel RoomB | Anti Channel Join…'); [void](Win 'doa_settings'); Check-W 'doa_settings' 'page_antichanneljoin/ruleEnabled' 0; Ok-Settings
}
T 'plugin: TeamSpeak quits cleanly and starts again' {
    $z = Dumps; foreach ($w in 'General Options…', 'Themes…') { [void](E "topmenu $w") }
    Need (Stop-TS3Client) 'it was not running'; Need (-not (Close-TS3ErrorReports 5) -and (Dumps) -eq $z) 'it crashed while quitting'
    Need (@(Doa '\[core\] shutdown').Count -ge 1) 'DOA did not shut down'; $script:t0 = Get-Date; Start-TS3Client -E2E
    Need (WaitDoa 'Top menu installed' 40) 'no menu after the start'; Start-Sleep 3
}
T 'plugin: an update is downloaded, installed and used after a restart' {
    # this build with a DLL one byte longer, offered as version 99.0.0 by a server that answers like GitHub
    $dll = Join-Path (Get-TS3PluginDir) 'doa_plugin_win64.dll'; $was = [IO.File]::ReadAllBytes($dll); $new = $was + [byte]0
    $memory = [IO.MemoryStream]::new(); $zip = [IO.Compression.ZipArchive]::new($memory, 'Create', $true)
    $version = [regex]::Match((Get-Content 'plugins/doa_plugin/CMakeLists.txt' -Raw), 'DOA_VERSION (\S+)\)').Groups[1].Value
    $ini = [Text.Encoding]::UTF8.GetBytes("Name = DOA Plugin for TeamSpeak 3`nType = Plugin`nAuthor = Hüseyin Yamakoğlu`nVersion = $version`nPlatforms = win64`nDescription = `"test`"`n")
    foreach ($f in @{ Name = 'package.ini'; Data = $ini }, @{ Name = 'plugins/doa_plugin_win64.dll'; Data = $new }) { $s = $zip.CreateEntry($f.Name).Open(); $s.Write($f.Data, 0, $f.Data.Length); $s.Close() }
    $zip.Dispose(); $package = $memory.ToArray(); $sha = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($package)).ToLower()
    $path = '/huseyinymk/doa-plugin-for-teamspeak-3/releases/download/v99.0.0/doa_plugin-99.0.0.ts3_plugin'
    $answer = [Text.Encoding]::UTF8.GetBytes((@{ tag_name = 'v99.0.0'; body = "### Added`n`n- **Automatic updates**"; assets = @(@{ name = 'doa_plugin-99.0.0.ts3_plugin'; size = $package.Length; digest = "sha256:$sha"; browser_download_url = "https://github.com$path" }) } | ConvertTo-Json -Depth 5))
    $web = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, 0); $web.Start()
    $job = Start-ThreadJob {
        $listener = $using:web; $answer = $using:answer; $package = $using:package; $path = $using:path
        while ($true) {
            $client = $listener.AcceptTcpClient(); $stream = $client.GetStream(); $buffer = [byte[]]::new(8192)
            $asked = [Text.Encoding]::ASCII.GetString($buffer, 0, $stream.Read($buffer, 0, 8192))
            $body = if ($asked.StartsWith('GET /latest ')) { $answer } elseif ($asked.StartsWith("GET $path ")) { $package } else { [byte[]]::new(0) }
            $head = [Text.Encoding]::ASCII.GetBytes("HTTP/1.1 200 OK`r`nContent-Length: $($body.Length)`r`nConnection: close`r`n`r`n")
            $stream.Write($head, 0, $head.Length); $stream.Write($body, 0, $body.Length); $client.Close()
        }
    }
    try {
        $id = (Get-Process ts3client_win64).Id; [void](E "updates http://127.0.0.1:$($web.LocalEndpoint.Port)/latest")
        Page 'General'; Click-W 'doa_settings' 'page_general/checkNow'; Need (Win 'doa_update') 'no window'; [void](E 'dialog doa_update shot update_offered')
        $right = $package[-1]; $package[-1] = $right -bxor 1  # (the server sends the same array) a file that is not the published one
        Click-W 'doa_update' 'install'; Need (Until { (V 'dialog doa_update get text') -match 'could not be installed: the downloaded file is not the published one' } 30) "a wrong file: $(V 'dialog doa_update get text')"
        [void](E 'dialog doa_update shot update_failed'); Need ((Get-Item $dll).Length -eq $was.Length) 'the wrong file was installed'; $package[-1] = $right
        Click-W 'doa_update' 'later'; [void](Gone 'doa_update'); Click-W 'doa_settings' 'page_general/checkNow'; [void](Win 'doa_update')
        Click-W 'doa_update' 'install'; Need (Until { (V 'dialog doa_update get text') -match '99\.0\.0 is installed' } 30) "after Download and Install: $(V 'dialog doa_update get text')"
        [void](E 'dialog doa_update shot update_installed'); Need ((Get-Process ts3client_win64).Id -eq $id) 'TeamSpeak restarted without being asked'
        Need ((Get-Item $dll).Length -eq $new.Length) 'the new DLL is not there'; Need (-not (Test-Path (Join-Path $E2EDataDir 'update'))) 'the package was kept'
        $z = Dumps; $script:t0 = Get-Date; Click-W 'doa_update' 'install'
        Need (Until { $p = Get-Process ts3client_win64 -ErrorAction SilentlyContinue; $p -and $p.Id -ne $id } 60) 'TeamSpeak did not come back'
        Need (WaitDoa 'Top menu installed' 40) 'DOA is not there after the restart (or without the options of the command line)'; Need ((Dumps) -eq $z) 'it crashed'
        Need (Until { -not (Test-Path "$dll.old") }) 'the old DLL was kept'; Need (Until { (E 'windows') -match '^OK' } 20) 'the testkit does not answer'
    } finally { $web.Stop(); Remove-Job $job -Force; [void](Stop-TS3Client); [IO.File]::WriteAllBytes($dll, $was); Remove-Item "$dll.old" -ErrorAction SilentlyContinue; Start-TS3Client -E2E; [void](Until { (E 'windows') -match '^OK' } 40) }
}

# ---------------------------------------------------------------- summary
if (-not $results.Count) { Write-Host "No test's name matches '$Only'." -ForegroundColor Red; exit 2 }
$bad = @($results | Where-Object { -not $_.Ok })
Write-Host ("`n{0} of {1} tests passed." -f ($results.Count - $bad.Count), $results.Count) -ForegroundColor $(if ($bad) { 'Red' } else { 'Green' })
$bad | ForEach-Object { Write-Host "  FAIL $($_.Name): $($_.Why)" -ForegroundColor Red }
Write-Host 'TeamSpeak still runs with the test data and the testkit. When you are done: .\scripts\e2e-end.ps1' -ForegroundColor Yellow
exit $bad.Count
