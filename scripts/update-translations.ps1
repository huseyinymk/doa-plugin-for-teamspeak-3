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
  Keeps the translations (plugins/doa_plugin/resources/i18n/<code>.json) in step with the texts in the sources.
.DESCRIPTION
  The texts are written in English in the code: i18n("…"), i18nc("context", "…"), I18N_NOOP("…"), and the labels of
  resources/themes/roles.json. A translation file maps each of them to its translation; the key of an i18nc() text is
  "context|text". Without options this drops translations of texts that are gone and lists what is missing.
.EXAMPLE
  .\scripts\update-translations.ps1                      # tidy the files, show what is missing
  .\scripts\update-translations.ps1 -Check               # change nothing; exit code 1 if anything is missing or wrong
  .\scripts\update-translations.ps1 -Export texts.tsv    # number, source files, context, text (for a translator)
  .\scripts\update-translations.ps1 -Import de.tsv -Language de -List texts.tsv   # lines "number<TAB>translation"
#>
[CmdletBinding()]
param([switch] $Check, [string] $Export, [string] $Import, [string] $Language, [string] $List)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Common.ps1')
$plugin = Join-Path $RepoRoot 'plugins\doa_plugin'
$dir = Join-Path $plugin 'resources\i18n'
$utf8 = [Text.UTF8Encoding]::new($false)

# "a\n" "b" as written in C++ -> the text
function ConvertFrom-CppString([string] $literals) {
    $all = foreach ($m in [regex]::Matches($literals, '"((?:[^"\\]|\\.)*)"')) { $m.Groups[1].Value }
    [regex]::Replace(($all -join ''), '\\(u([0-9A-Fa-f]{4})|.)', {
        param($m)
        if ($m.Groups[2].Success) { return [string][char][Convert]::ToInt32($m.Groups[2].Value, 16) }
        switch -CaseSensitive ($m.Groups[1].Value) { 'n' { "`n" } 't' { "`t" } default { $_ } }
    })
}

# key -> @{ Text; Context; Files }
function Get-SourceTexts {
    $found = [Collections.Generic.SortedDictionary[string, object]]::new([StringComparer]::Ordinal)
    function Add([string] $text, [string] $context, [string] $file) {
        $key = if ($context) { "$context|$text" } else { $text }
        if (-not $found.ContainsKey($key)) { $found[$key] = @{ Text = $text; Context = $context; Files = [Collections.Generic.List[string]]::new() } }
        if (-not $found[$key].Files.Contains($file)) { $found[$key].Files.Add($file) }
    }
    $strings = '((?:"(?:[^"\\\n]|\\.)*"\s*)+)'
    foreach ($f in Get-ChildItem (Join-Path $plugin 'src') -Recurse -Include *.cpp, *.h) {
        if ($f.BaseName -eq 'i18n') { continue }
        $code = [IO.File]::ReadAllText($f.FullName)
        foreach ($m in [regex]::Matches($code, "\b(?:i18n|I18N_NOOP|QT_TEXT)\(\s*$strings\)")) { Add (ConvertFrom-CppString $m.Groups[1].Value) '' $f.Name }
        foreach ($m in [regex]::Matches($code, "\bi18nc\(\s*$strings,\s*$strings\)")) { Add (ConvertFrom-CppString $m.Groups[2].Value) (ConvertFrom-CppString $m.Groups[1].Value) $f.Name }
    }
    foreach ($r in Get-Content (Join-Path $plugin 'resources\themes\roles.json') -Raw | ConvertFrom-Json) { Add $r.label '' 'roles.json' }
    $found
}

function Read-Translations([string] $path) {
    $map = [Collections.Generic.Dictionary[string, string]]::new([StringComparer]::Ordinal)
    $doc = [Text.Json.JsonDocument]::Parse([IO.File]::ReadAllText($path))
    foreach ($p in $doc.RootElement.EnumerateObject()) { $map[$p.Name] = $p.Value.GetString() }
    $map
}
function Write-Translations([string] $path, $map, $texts) {
    $o = [Text.Json.JsonSerializerOptions]::new(); $o.Encoder = [Text.Encodings.Web.JavaScriptEncoder]::UnsafeRelaxedJsonEscaping
    $lines = foreach ($k in $texts.Keys) { if ($map.ContainsKey($k) -and $map[$k]) { '  ' + [Text.Json.JsonSerializer]::Serialize([string]$k, $o) + ': ' + [Text.Json.JsonSerializer]::Serialize([string]$map[$k], $o) } }
    [IO.File]::WriteAllText($path, "{`n" + ($lines -join ",`n") + "`n}`n", $utf8)
}

# What a translation must keep: placeholders, tags, commands, names of the built-in themes, a menu's "…", blanks at the ends. '' = fine
function Test-Translation([string] $text, [string] $translation) {
    $parts = { param($s, $rx) (([regex]::Matches($s, $rx) | ForEach-Object Value | Sort-Object -CaseSensitive) -join ' ') }
    foreach ($rx in '%\d', '\{[a-zA-Z]+\}', '</?[a-z]+[^>]*>', '/doa( [a-z]+)?', 'DOA Plugin Extra Info', 'DOA Plugin for TeamSpeak 3', 'DOA Plugin', '(?<![A-Za-z])(?:Normal|Dark|Black)(?![A-Za-z])') {
        if ($text -cnotmatch $rx -and $translation -cnotmatch $rx) { continue }  # (most texts: a third of the time)
        $want = & $parts $text $rx; $has = & $parts $translation $rx
        if ($want -cne $has) { return "has [$has] instead of [$want]" }
    }
    if ($text.EndsWith([char]0x2026) -and $translation -notmatch '(\u2026|\.\.\.|\u2026\u2026|\u22EF)$') { return 'lost its "…" at the end' }
    foreach ($end in '^\s*', '\s*$') { if ([regex]::Match($text, $end).Value -cne [regex]::Match($translation, $end).Value) { return 'other blanks at an end' } }
    if ($text -match '^DOA Plugin: [^%]+$' -and $utf8.GetByteCount($translation) -gt 118) { return 'too long for a hotkey (127 bytes, 9 of them for direction marks)' }
    $amp = { param($s) [regex]::Matches($s, '&(?!&|amp;|lt;|gt;|nbsp;|lrm;)').Count }
    if ((& $amp $translation) -gt (& $amp $text)) { return 'an "&" the English text does not have' }
    ''
}

$texts = Get-SourceTexts
if ($Export) {
    $n = 0
    $rows = foreach ($k in $texts.Keys) { $n++; $e = $texts[$k]; "$n`t$($e.Files -join ',')`t$($e.Context)`t$($e.Text.Replace('\', '\\').Replace("`n", '\n').Replace("`t", '\t'))" }
    [IO.File]::WriteAllLines((Join-Path $PWD $Export), $rows, $utf8)
    "$n texts written to $Export"
    return
}
if ($Import) {
    $keys = @{}
    foreach ($row in [IO.File]::ReadAllLines((Resolve-Path $List))) { $c = $row.Split("`t", 4); $t = [regex]::Replace($c[3], '\\(.)', { param($m) switch -CaseSensitive ($m.Groups[1].Value) { 'n' { "`n" } 't' { "`t" } default { $_ } } }); $keys[$c[0]] = if ($c[2]) { "$($c[2])|$t" } else { $t } }
    $path = Join-Path $dir "$Language.json"
    $map = if (Test-Path $path) { Read-Translations $path } else { [Collections.Generic.Dictionary[string, string]]::new([StringComparer]::Ordinal) }
    $taken = 0; $bad = 0
    foreach ($row in [IO.File]::ReadAllLines((Resolve-Path $Import))) {
        if ($row -notmatch '^\s*(\d+)\t(.*)$') { continue }
        $number = $Matches[1]; $value = [regex]::Replace($Matches[2], '\\(.)', { param($m) switch -CaseSensitive ($m.Groups[1].Value) { 'n' { "`n" } 't' { "`t" } default { $_ } } })
        if (-not $keys.ContainsKey($number)) { "${number}: no such text"; $bad++; continue }
        $key = $keys[$number]
        if (-not $texts.ContainsKey($key)) { continue }  # gone from the sources meanwhile
        $why = Test-Translation $texts[$key].Text $value
        if ($why) { "${number}: $why | $($texts[$key].Text.Replace("`n", '\n')) | $($value.Replace("`n", '\n'))"; $bad++; continue }
        $map[$key] = $value; $taken++
    }
    Write-Translations $path $map $texts
    "${Language}: $taken taken, $bad refused, $(@($texts.Keys | Where-Object { -not $map.ContainsKey($_) }).Count) of $($texts.Count) still missing"
    exit [int]($bad -gt 0)
}
$problems = 0
foreach ($f in Get-ChildItem $dir -Filter *.json | Sort-Object Name) {
    $map = Read-Translations $f.FullName
    $missing = @($texts.Keys | Where-Object { -not $map.ContainsKey($_) -or -not $map[$_] })
    $gone = @($map.Keys | Where-Object { -not $texts.ContainsKey($_) })
    $wrong = @(foreach ($k in $texts.Keys) { if ($map.ContainsKey($k) -and $map[$k]) { $why = Test-Translation $texts[$k].Text $map[$k]; if ($why) { "$why | $($k.Replace("`n", '\n'))" } } })
    if ($missing -or $gone -or $wrong) {
        $problems++
        "$($f.BaseName): $($missing.Count) missing, $($gone.Count) no longer used, $($wrong.Count) wrong"
        $missing | Select-Object -First 5 | ForEach-Object { "    missing: $($_.Replace("`n", '\n'))" }
        $wrong | Select-Object -First 10 | ForEach-Object { "    wrong: $_" }
    }
    if (-not $Check) { Write-Translations $f.FullName $map $texts }
}
"$($texts.Count) texts, $(@(Get-ChildItem $dir -Filter *.json).Count) languages, $problems with problems"
exit [int]($problems -gt 0)
