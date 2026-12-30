#requires -Version 5.1
# SPDX-License-Identifier: MIT
# Optional local copies. Never run this from Start-HD, the editor or a build.
$ErrorActionPreference = 'Stop'
if (![IO.Path]::IsPathRooted($env:LOCALAPPDATA)) { throw 'Missing local profile' }
$old = Join-Path $env:LOCALAPPDATA 'PastPerihelion-Relay-HD\Saved\SaveGames'
$new = Join-Path $env:LOCALAPPDATA 'PastPerihelion-Meridian-HD\Saved\SaveGames'
function Confirm-RecordLocation([string]$Folder) {
    $part = [IO.DirectoryInfo]::new($Folder)
    while ($part -and $part.FullName -ne $env:LOCALAPPDATA) {
        if ($part.Exists -and ($part.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw 'A redirected profile requires manual review.'
        }
        $part = $part.Parent
    }
}
Confirm-RecordLocation $old
Confirm-RecordLocation $new
$added = 0
foreach ($i in 0..3) {
    $name = "PerihelionPrism010_$i.sav"
    $source = Join-Path $old $name
    $copy = Join-Path $new $name
    if (!(Test-Path -LiteralPath $source -PathType Leaf)) { continue }
    if ((Test-Path -LiteralPath $copy) -or (Test-Path -LiteralPath (Join-Path $new "PerihelionPrism011_$i.sav"))) {
        Write-Output "Slot $i is in use. Skipped."
        continue
    }
    $file = Get-Item -LiteralPath $source -Force
    if (($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $file.Length -lt 12 -or $file.Length -gt 1MB) {
        throw "Review slot $i before importing."
    }
    $null = [IO.Directory]::CreateDirectory($new)
    [IO.File]::Copy($source, $copy, $false)
    if ((Get-FileHash -LiteralPath $copy).Hash -ne (Get-FileHash -LiteralPath $source).Hash) {
        throw "Check copy of slot $i."
    }
    $added++
}
Write-Output "Copied $added Relay records. No records were replaced. Start with Start-HD.cmd."
