#requires -Version 7.0
# SPDX-License-Identifier: MIT
# Every run gets its own offscreen game, profile and output. Complete takes
# record UE's non-real-time mixer and game viewport. No desktop or system mix.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Engine,
    [ValidateSet('Proof','Branches','Samples','Movie','Listener','Screening')][string]$Mode='Proof',
    [int]$Width=1920,[int]$Height=1080,
    [string]$Python='python',[string]$FFmpeg='ffmpeg',
    [string]$OutputRoot,[switch]$English,[switch]$Large,[switch]$Synchronous)
$ErrorActionPreference='Stop'
$here=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$bin=Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
if(!$OutputRoot){$OutputRoot=Join-Path $here 'Saved/MeridianRuns'}
if(!(Test-Path -LiteralPath $bin -PathType Leaf)){throw "Missing editor $bin"}
$id='Meridian-'+[Guid]::NewGuid().ToString('N')
$profile=(New-Item -ItemType Directory -Path (Join-Path $OutputRoot $id)).FullName.Replace('\','/')
$log="$profile/Test.log"
"PROFILE $profile"
$geometry=$Mode -in 'Proof','Branches','Samples'
$movie=$Mode -eq 'Movie'
if($Mode -in 'Movie','Samples'){
    if($Width -ne 1920 -or $Height -ne 1080){throw 'The shot list requires 1920 x 1080'}
    if($English -or $Large){throw 'The shot list is recorded with the standard Chinese interface'}
}
if($movie -and (Get-Item -LiteralPath $profile).PSDrive.Free -lt 62GB){throw 'Allow 62 GiB for a new take'}
$arguments=@("$here/PastPerihelion.uproject",'-game','-RenderOffscreen',"-UserDir=$profile/","-Gallery=$id","-abslog=$log",
    '-unattended','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages','-windowed','-NoSteam','-NoLiveCoding',
    "-ResX=$Width","-ResY=$Height",'-ForceRes','-PPCompact',
    '-ExecCmds=au.nrt.RenderEveryTick 0,au.NeverMuteNonRealtimeAudioDevices 1,t.MaxFPS 60,ImageWriteQueue.MaxConcurrency 4,r.Streaming.PoolSize 524,r.ScreenPercentage 100')
$arguments+=if($English){'-PPEnglish'}else{'-PPChinese'}
if($Large){$arguments+='-PrismLarge'}
if($geometry){$arguments+='-PrismInk'}
if($Mode -notin 'Proof','Branches'){
    $arguments+=@('-AudioMixer','-DeterministicAudio','-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0')
}else{$arguments+=@('-NoSound','-UseFixedTimeStep','-FPS=30')}
if($Mode -ne 'Screening'){$arguments+='-PrismPhoto'}
switch($Mode){
    'Proof'     {$arguments+='-MeridianProof'}
    'Branches'  {$arguments+='-MeridianBranches'}
    'Listener'  {$arguments+='-MeridianListener'}
    'Screening' {$arguments+=@('-PrismMedia','-PrismTiming','-MeridianMaster')}
    default     {$arguments+=@('-UseFixedTimeStep','-FPS=60','-MeridianTour')
        if(!$movie){$arguments+='-MeridianSamples'}
        elseif(!$Synchronous){$arguments+='-MeridianParallel'}
    }
}
& $bin @arguments | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'PRISM_PASS' -Quiet)){throw "Review $log"}
if(Select-String -LiteralPath $log -Pattern 'Could not find Glyph Index|Failed to compile Material|PRISM_FAIL|Ensure condition failed|MERIDIAN_MISSING_SCORE|MERIDIAN_MESH_MISSING' -Quiet){
    throw "Unexpected runtime diagnostics in $log"
}
if($geometry){
    & $Python -B "$PSScriptRoot/KeplerTypeAudit.py" $log --strict --json "$profile/Type.json"
    if($LASTEXITCODE){throw 'Typography check failed'}
}
if($movie){
    & $Python -B -u "$PSScriptRoot/MeridianCapture.py" "$profile/Saved" "$profile/Meridian-0.1.1-Gameplay60.mp4" --gallery $id --ffmpeg $FFmpeg
    if($LASTEXITCODE){throw 'Movie verification failed'}
}
Select-String -LiteralPath $log -Pattern 'PRISM_PASS|MERIDIAN_.*_OK|MERIDIAN_FRAME_QUEUE|MERIDIAN_LEGATO' |
    ForEach-Object {$_.Line}
