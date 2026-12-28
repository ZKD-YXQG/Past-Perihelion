# SPDX-License-Identifier: MIT
param([string]$Engine='H:/Unreal/UE_5.8',[string]$Gallery='Vector10',[switch]$Motion,[int]$Width=1920,[int]$Height=1080,[switch]$English)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
if($Gallery -notmatch '^[A-Za-z0-9_-]+$' -or (Test-Path "Saved/Screenshots/$Gallery")){throw 'Choose a new capture name'}
$log="$pwd/Saved/$Gallery.log"
$opts=@("$pwd/PastPerihelion.uproject",'-game','-PrismPhoto','-PrismVectorProof',"-Gallery=$Gallery",'-unattended','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages','-windowed','-NoSteam','-NoLiveCoding',"-abslog=$log",'-NoSound','-PPCompact','-RenderOffscreen','-ForceRes',"-ResX=$Width","-ResY=$Height",'-UseFixedTimeStep','-FPS=60','-ExecCmds=t.MaxFPS 60,r.ScreenPercentage 100,r.Streaming.PoolSize 625')
if($Motion){$opts+='-PrismMotion'}
if($English){$opts+='-PPEnglish'}else{$opts+='-PPChinese'}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @opts|Out-Null
if($LASTEXITCODE -or !(Select-String 'RCS_CHECKED' $log -Quiet)){throw "Check the flight recorder in $log"}
$needed=if($Motion){0..839}else{58,158,209,337,423,533,684}
foreach($n in $needed){if(!(Test-Path ("Saved/Screenshots/$Gallery/Turn-{0:D4}.png" -f $n))){throw "Missing manoeuvre frame $n"}}
"VERIFIED 12 hardpoints and $($needed.Count) captures"
