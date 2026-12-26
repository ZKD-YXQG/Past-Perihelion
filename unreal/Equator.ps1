#requires -Version 7
# Native 60 Hz film, isolated from the archived 0.0.5 cache.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Workspace,
    [string]$Python='python',[string]$Blender='blender',[string]$FFmpeg='ffmpeg',
    [string]$Shots='limb,wake,keel,helm,crossing,vault,glass,nova,flash,failure,stream,puncture,orbit,fall,plough,hush,pulse',
    [ValidateRange(0,256)][int]$Samples=0,
    [switch]$PrepareOnly,[switch]$PrintOnly,[switch]$Finish,[switch]$Software,
    [string]$Mix=''
)
$ErrorActionPreference='Stop'
$homeDir=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Workspace)
Set-Location $PSScriptRoot
function Invoke-EquatorPython {
    & $Python @args
    if($LASTEXITCODE){throw "Stage failed ($($args[0]))"}
}
$env:PP_FRAME_ROOT=Join-Path $homeDir 'Negative'
$env:PP_RATE='60'
$env:VIGIL_SAVE='0'
$raw=Join-Path $env:PP_FRAME_ROOT '3840_60'
$quality=@{limb=4;wake=4;keel=4;helm=3;crossing=3;vault=3;glass=3;nova=5;flash=3;failure=3;stream=3;puncture=3;orbit=2;fall=3;plough=2;hush=2;pulse=3}
[void][IO.Directory]::CreateDirectory($raw)
$counts=Invoke-EquatorPython -c 'import sys,json;sys.path.insert(0,"Art/Prologue");from Edit import length;print(json.dumps(length))' | ConvertFrom-Json -AsHashtable
$chosen=$Shots.Split(',')|ForEach-Object {$_.Trim().ToLowerInvariant()}
foreach($name in $chosen){if(!$quality.ContainsKey($name)){throw "Unknown shot $name"}}
if(!$PrintOnly){
    if(!(Test-Path Saved/Reel/Seam.png)){Invoke-EquatorPython Art/Prologue/Fabricate.py}
    if(!(Test-Path Saved/Reel/Belt.exr)){Invoke-EquatorPython Art/Prologue/Sidereal.py}
    if('failure' -in $chosen -or 'helm' -in $chosen){Invoke-EquatorPython Art/Prologue/Telemetry.py --fps 60 --refresh}
    Invoke-EquatorPython Art/Prologue/FlightLog.py
    if($PrepareOnly){return}
    foreach($key in $chosen){
        if(Test-Path "$raw/PAUSE"){Write-Output 'Paused at shot boundary';return}
        $total=[int]$counts[$key]*60
        $spp=if($Samples){$Samples}else{$quality[$key]}
        if(Test-Path "$raw/$key.samples"){$spp=[int](Get-Content -LiteralPath "$raw/$key.samples" -First 1)}
        if($spp -lt 1 -or $total -lt 1){throw 'Invalid shot plan'}
        & $Blender -b --factory-startup -t 5 --python-exit-code 1 -P Art/Prologue/Camera.py -- $key 3840 $spp "native=1:$total"
        if($LASTEXITCODE -or @(Get-ChildItem -Path "$raw/$key" -Filter '????.jpg' -File).Count -ne $total){throw "Incomplete $key"}
    }
}
if($Finish -or $PrintOnly){
    $opts=@('Art/Prologue/NativePrint.py',$homeDir,'--ffmpeg',$FFmpeg,'--editions','game,zh,en,compact')
    if($Software){$opts+='--software'}
    if($Mix){$opts+=@('--audio',$Mix)}
    Invoke-EquatorPython @opts
}
