#requires -Version 7
[CmdletBinding()]
param(
    [string]$Shots='limb,wake,keel,helm,crossing,vault,glass,nova,flash,failure,stream,puncture,orbit,fall,plough,hush,pulse',
    [string]$Blender='blender',
    [string]$Python='python',
    [string]$FFmpeg='ffmpeg',
    [ValidateRange(320,8192)][int]$Width=3840,
    [ValidateSet(24,30,48,60)][int]$Rate=60,
    [ValidateRange(0,1024)][int]$Samples=0,
    [switch]$Finish,
    [switch]$Mobile,
    [switch]$PrepareOnly
)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
function Invoke-FilmPython {
    & $Python @args
    if($LASTEXITCODE){throw "Film stage failed: $($args[0])"}
}
$quality=@{limb=22;wake=22;keel=24;helm=21;crossing=19;vault=21;glass=20;nova=20;flash=20;failure=20;stream=17;puncture=17;orbit=16;fall=16;plough=17;hush=17;pulse=20}
$chosen=$Shots.Split(',')|ForEach-Object {$_.Trim().ToLowerInvariant()}
foreach($name in $chosen){if(!$quality.ContainsKey($name)){throw "Unknown shot $name"}}
$frameRoot=if($env:PP_FRAME_ROOT){$env:PP_FRAME_ROOT}else{"Saved/HFR"}
$frames=Join-Path $frameRoot "${Width}_$Rate"
New-Item -ItemType Directory -Force $frames |Out-Null
if(!(Test-Path -LiteralPath Saved/Reel/Seam.png)){Invoke-FilmPython Art/Prologue/Fabricate.py}
if(!(Test-Path -LiteralPath Saved/Reel/Belt.exr)){Invoke-FilmPython Art/Prologue/Sidereal.py}
if('failure' -in $chosen -or 'helm' -in $chosen){Invoke-FilmPython Art/Prologue/Telemetry.py --fps $Rate}
if($Finish -or $PrepareOnly){
    if(!(Test-Path Audio/Vigil-Master.wav)){
        Invoke-FilmPython Audio/impact.py
        Invoke-FilmPython Audio/Rift.py
        Invoke-FilmPython Audio/Afterglow.py
    }
    Invoke-FilmPython Audio/InstrumentPass.py
}
if($PrepareOnly){return}
$env:VIGIL_SAVE='1'
$env:PP_RATE="$Rate"
foreach($scene in $chosen){
    if((Test-Path -LiteralPath "Saved/Reel/stop_$scene") -or (Test-Path -LiteralPath "$frames/PAUSE")){return}
    $spp=if($Samples){$Samples}else{$quality[$scene]}
    Write-Output "$(Get-Date -Format s) $scene  ${Rate} fps  $spp spp"
    & $Blender -b --factory-startup -t 4 --python-exit-code 1 -P Art/Prologue/Camera.py -- $scene $Width $spp all
    if($LASTEXITCODE){throw "Renderer stopped during $scene"}
    if((Test-Path -LiteralPath "Saved/Reel/stop_$scene") -or (Test-Path -LiteralPath "$frames/PAUSE")){return}
}
if($Finish){
    $switches=@('--ffmpeg',$FFmpeg,'--width',"$Width",'--fps',"$Rate")
    if($Mobile){$switches+='--mobile'}
    Invoke-FilmPython Art/Prologue/Finish.py @switches
}
