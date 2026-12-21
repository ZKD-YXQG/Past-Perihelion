param(
    [string]$Shots='limb,wake,keel,helm,crossing,vault,glass,flash,failure,stream,puncture,orbit,fall,plough,hush,pulse',
    [string]$Blender='blender',
    [int]$Width=2560,
    [int]$Samples=22
)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$env:VIGIL_SAVE='1'
foreach($scene in $Shots.Split(',')){
    if($scene -notmatch '^[a-z]+$'){throw 'Supply scene names from Art/Prologue/Edit.py'}
    if(Test-Path -LiteralPath "Saved/Reel/stop_$scene"){break}
    Write-Output "$(Get-Date -Format s) RENDER $scene"
    & $Blender -b --factory-startup -t 5 --python-exit-code 1 -P Art/Prologue/Camera.py -- $scene $Width $Samples all
    if($LASTEXITCODE){throw "Renderer stopped during $scene"}
    if(Test-Path -LiteralPath "Saved/Reel/stop_$scene"){break}
}
