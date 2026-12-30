#requires -Version 5.1
# SPDX-License-Identifier: MIT
# Use only synthetic slots under a new, private fixture directory.
$ErrorActionPreference = 'Stop'
$here = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$profileRoot = Join-Path $here ('Saved\Check-Import-' + [Guid]::NewGuid().ToString('N'))
$source = Join-Path $profileRoot 'PastPerihelion-Relay-HD\Saved\SaveGames'
$dest = Join-Path $profileRoot 'PastPerihelion-Meridian-HD\Saved\SaveGames'
$before = $env:LOCALAPPDATA
try {
    $env:LOCALAPPDATA = $profileRoot
    $test = Join-Path $here 'Art\Prologue\Import-010.ps1'
    & $test
    if (Test-Path -LiteralPath $dest) { throw 'Empty profile created' }
    $null = [IO.Directory]::CreateDirectory($source)
    $null = [IO.Directory]::CreateDirectory($dest)
    foreach ($i in 0..4) {
        [IO.File]::WriteAllText((Join-Path $source "PerihelionPrism010_$i.sav"),"Synthetic old $i")
    }
    $keep = Join-Path $dest 'PerihelionPrism011_1.sav'
    $prior = Join-Path $dest 'PerihelionPrism010_3.sav'
    [IO.File]::WriteAllText($keep,'Keep manual slot 1')
    [IO.File]::WriteAllText($prior,'Keep prior slot 3')
    & $test
    & $test
    if (@(Get-ChildItem -LiteralPath $dest -File).Count -ne 4) { throw 'Imported unexpected slots' }
    foreach ($i in 0,2) {
        if ([IO.File]::ReadAllText((Join-Path $dest "PerihelionPrism010_$i.sav")) -ne "Synthetic old $i") { throw 'Copy differs' }
    }
    foreach ($i in 0..4) {
        if ([IO.File]::ReadAllText((Join-Path $source "PerihelionPrism010_$i.sav")) -ne "Synthetic old $i") { throw 'Source modified' }
    }
    if ([IO.File]::ReadAllText($keep) -ne 'Keep manual slot 1' -or [IO.File]::ReadAllText($prior) -ne 'Keep prior slot 3') { throw 'Replaced slot' }
    'PROFILE_IMPORT_OK empty profile, slots 0 and 2, idempotent, originals and other slots retained'
} finally {
    $env:LOCALAPPDATA = $before
}
