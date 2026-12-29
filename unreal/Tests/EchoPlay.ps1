#requires -Version 7.0
# SPDX-License-Identifier: MIT
# Ship testing is handled separately by PrismInstall.ps1.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Engine,
    [Parameter(Mandatory)][string]$Output,
    [ValidateSet('Signals','Movie','Samples')][string]$Mode='Signals',
    [switch]$English,[switch]$Large,
    [ValidateRange(1280,3840)][int]$Width=1920,[ValidateRange(720,2160)][int]$Height=1080,
    [string]$PreviousProfile,
    [ValidateRange(0,3460)][int]$ReuseFrames=0,
    [string]$Python='python',[string]$FFmpeg='ffmpeg'
)
$ErrorActionPreference='Stop'
$homeDir=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$project=Join-Path $homeDir 'PastPerihelion.uproject'
$program=(Resolve-Path -LiteralPath (Join-Path $Engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe')).Path
if(Test-Path -LiteralPath $Output){throw 'Choose an empty new path for the test profile'}
if($Mode -eq 'Movie' -and ($Width -ne 1920 -or $Height -ne 1080)){throw 'Reference recording is 1920 x 1080'}
$dest=(New-Item -ItemType Directory -Path $Output).FullName
$free=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($dest)).AvailableFreeSpace
if($Mode -eq 'Movie' -and $free -lt 35GB){throw 'Low space for full PNG recording'}
$gallery="Echo$Mode"
$pickup=@()
if($PreviousProfile -or $ReuseFrames){
    if(!$PreviousProfile -or !$ReuseFrames -or $Mode -ne 'Movie'){throw 'Choose Movie with a previous profile and a prefix length'}
    $before=(Resolve-Path -LiteralPath (Join-Path $PreviousProfile "Saved/Screenshots/$gallery")).Path
    $next=(New-Item -ItemType Directory -Path (Join-Path $dest "Saved/Screenshots/$gallery")).FullName
    # Retain a dozen independently rendered common frames for a seam check.
    for($i=0;$i -lt $ReuseFrames+12;$i++){
        $file=Join-Path $before ('E{0:D4}.png' -f $i)
        $part=Get-Item -LiteralPath $file
        if($part.Length -lt 4096 -or $part.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)){throw "Invalid still $i"}
        if($i -lt $ReuseFrames){Copy-Item -LiteralPath $file -Destination $next}
    }
    $pickup=@('--compare-prefix',$before,'--reuse',"$ReuseFrames")
}
$log=Join-Path $dest ($gallery+'.log')

$job=@($project,'-game','-PrismPhoto','-RenderOffscreen',("-UserDir="+$dest.Replace('\','/')+"/"),
       "-Gallery=$gallery","-abslog=$log",'-unattended','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages',
       '-windowed','-NoSteam','-NoLiveCoding',"-ResX=$Width","-ResY=$Height",'-ForceRes','-UseFixedTimeStep','-PPCompact')
if($ReuseFrames){$job+="-EchoFirstImage=$ReuseFrames"}
if($English){$job+='-PPEnglish'}else{$job+='-PPChinese'}
if($Large){$job+='-PrismLarge'}
if($Mode -eq 'Signals'){
    $job+=@('-EchoProof','-NoSound','-FPS=30','-PrismInk','-ExecCmds=t.MaxFPS 30,r.ScreenPercentage 100')
}else{
    $job+=@('-EchoWitness','-FPS=60','-AudioMixer','-DeterministicAudio',
            '-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0',
            '-ExecCmds=au.nrt.RenderEveryTick 0,au.NeverMuteNonRealtimeAudioDevices 1,t.MaxFPS 60,r.ScreenPercentage 100')
    if($Mode -eq 'Samples'){$job+=@('-EchoFramesOnly','-PrismInk')}
}
& $program @job | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'PRISM_PASS' -Quiet)){throw "Review $log"}
if(Select-String -LiteralPath $log -Pattern 'Could not find Glyph Index|Failed to compile Material .*M_(Echo|Relay)|PRISM_FAIL|Ensure condition failed' -Quiet){throw "Diagnostics in $log"}
$saved=Join-Path $dest 'Saved'
$frames=Join-Path $saved "Screenshots/$gallery"
$count=@(Get-ChildItem -LiteralPath $frames -Filter '*.png' -File).Count
$expected=@{Signals=18;Samples=51;Movie=7920}[$Mode]
if($count -ne $expected){throw "Expected $expected exposures, found $count"}
if($Mode -eq 'Movie'){
    & $Python "$PSScriptRoot/EchoCapture.py" $saved "$dest/Relay-0.1.0-Gameplay60.mp4" --gallery $gallery --ffmpeg $FFmpeg @pickup
}else{
    & $Python "$PSScriptRoot/KeplerTypeAudit.py" $log --strict --json "$dest/Type.json"
}
if($LASTEXITCODE){throw "Review $dest"}
"VERIFIED $Mode $count images in $dest"
