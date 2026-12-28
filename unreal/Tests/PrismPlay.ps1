param([ValidateSet('PrismPhoto','PrismCheck','PrismMedia','PrismRoute','PrismTouch','PrismWatch','PrismTransport','PrismStereo','PrismBook','PrismMeeting','PrismServiceProof','PrismFlightAudio','PrismShipTouch','PrismInspectionTour')][string]$Mode='PrismCheck',
[string]$Engine='H:/Unreal/UE_5.8',[int]$Width=1600,[int]$Height=900,
[string]$Gallery='Screen',[switch]$English,[switch]$Compact,[switch]$Audio,[switch]$Pair,[switch]$MobilePreview,
[ValidateSet(30,60)][int]$MediaRate=30,[switch]$Ink,[switch]$Large,[switch]$Motion,
[ValidateRange(50,100)][int]$ScenePercent=100,[switch]$Timing,[switch]$LoadingProof)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot/..
$log="$pwd/Saved/$Gallery.log"
$cmd=@("$pwd/PastPerihelion.uproject",'-game',("-"+$Mode),("-Gallery="+$Gallery),'-unattended','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages','-windowed',
       '-NoSteam','-NoLiveCoding',"-abslog=$log")
if($LoadingProof){
    if($Mode -ne 'PrismPhoto'){throw 'Use -LoadingProof with PrismPhoto'}
    $cmd+='-PrismLoadingProof'
}
if($Motion){
    if(($Mode -notin 'PrismMeeting','PrismInspectionTour' -and !$LoadingProof) -or $Gallery -notmatch '^[A-Za-z0-9_-]+$'){throw 'Choose a new gallery for PrismMeeting, PrismInspectionTour or PrismPhoto -LoadingProof'}
    if(Test-Path -LiteralPath "$pwd/Saved/Screenshots/$Gallery"){throw 'Choose an empty motion gallery name'}
    $cmd+='-PrismMotion'
}
if($Timing){
    if($Mode -ne 'PrismMedia' -or $Ink -or $Motion){throw 'Use -Timing with PrismMedia alone, without captures'}
    $cmd+='-PrismTiming'
}
if($Ink){$cmd+='-PrismInk'}
if($Large){$cmd+='-PrismLarge'}
if($English){$cmd+='-PPEnglish'}else{$cmd+='-PPChinese'}
if($Mode -eq 'PrismFlightAudio'){
    $Audio=$true
    $cmd+='-AudioMixer'
    if(Test-Path -LiteralPath 'Saved/FlightPickupTest.wav'){
        Rename-Item -LiteralPath 'Saved/FlightPickupTest.wav' -NewName ("FlightPickupTest-"+[guid]::NewGuid().ToString('N')+".wav")
    }
}
if($Mode -eq 'PrismStereo'){
    $Audio=$true
    $cmd+='-AudioMixer'
    if(Test-Path -LiteralPath 'Saved/PrismStereoQA.wav'){
        Rename-Item -LiteralPath 'Saved/PrismStereoQA.wav' -NewName ("PrismStereoQA-"+[guid]::NewGuid().ToString('N')+".wav")
    }
}
if(!$Audio){$cmd+='-NoSound'}
if($Compact){$cmd+='-PPCompact'}
if($MobilePreview){$cmd+=@('-FeatureLevelES31','-PPHandheld','-d3d11','-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=11')}
if($Mode -in 'PrismTouch','PrismTransport','PrismStereo','PrismBook','PrismMeeting','PrismServiceProof','PrismFlightAudio','PrismInspectionTour'){$cmd+='-PrismPhoto'}
if($Mode -eq 'PrismShipTouch'){$cmd+=@('-PrismPhoto','-PrismTouch')}
if($Mode -eq 'PrismWatch'){$cmd+='-PrismCheck';if($Pair){$cmd+='-PrismPair'}}
if($Mode -in 'PrismCheck','PrismRoute','PrismWatch'){$cmd+=@('-nullrhi','-UseFixedTimeStep','-FPS=30')}
else{
    $cap=if($Motion){60}elseif($Mode -eq 'PrismMedia'){$MediaRate}else{30}
    $cmd+=@('-RenderOffscreen','-ForceRes',"-ResX=$Width","-ResY=$Height","-ExecCmds=t.MaxFPS $cap,r.ScreenPercentage $ScenePercent,r.Streaming.PoolSize 625")
    if($Mode -notin 'PrismMedia','PrismTransport','PrismStereo','PrismFlightAudio'){$cmd+=@('-UseFixedTimeStep',"-FPS=$cap")}
}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @cmd | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'PRISM_PASS' -Quiet)){throw "Prism verification failed. Inspect $log"}
if(Select-String -LiteralPath $log -Pattern 'KEPLER_LIGHT missing or stale|KEPLER_SUIT (fallback|incomplete)|KEPLER_ROOF fallback|Failed to compile Material .+M_(Stillwater|Expedition|District|SurveyIce|LandingIce|SurveyFar)' -Quiet){throw "Check cabin shading in $log"}
if(!(Select-String -LiteralPath $log -Pattern 'KEPLER_STENCIL ground=1792\b' -Quiet)){throw "Check port and starboard registry in $log"}
if($MobilePreview -and !(Select-String -LiteralPath $log -Pattern 'KEPLER_BASIN tiles=64 faces=332928\b' -Quiet)){throw "Check tablet tile coverage in $log"}
if(Select-String -LiteralPath $log -Pattern 'KEPLER_HORIZON table missing or stale' -Quiet){throw "Update the ship visibility table"}
if($Timing){
    if(!(Select-String -LiteralPath $log -SimpleMatch 'KEPLER_LAMINATE complete=1 Expedition' -Quiet)){throw 'Suit material pending at entry'}
    if(Select-String -LiteralPath $log -Pattern 'PRISM_PLAYER_STALL|PRISM_STILL' -Quiet){throw 'Unexpected recovery or screenshot'}
    $measure=@(Select-String -LiteralPath $log -Pattern 'PRISM_TIMING reel=([0-5]) ')
    if($measure.Count -ne 6){throw 'Six timing records required'}
    for($i=0;$i -lt 6;$i++){
        if([int]$measure[$i].Matches[0].Groups[1].Value -ne $i){throw 'Unexpected timing order'}
    }
    $measure|ForEach-Object {$_.Line}
}
if($Motion){
    $take="$pwd/Saved/Screenshots/$Gallery"
    $total=if($Mode -eq 'PrismInspectionTour'){2700}elseif($LoadingProof){424}else{696}
    $prefix=if($Mode -eq 'PrismInspectionTour'){'Systems'}elseif($LoadingProof){'Chart'}else{'Meeting'}
    foreach($n in 0..($total-1)){
        $still=Join-Path $take ("$prefix-{0:D4}.png" -f $n)
        if(!(Test-Path -LiteralPath $still -PathType Leaf)){throw "Missing game frame $n"}
    }
    "KEPLER_MOTION frames=$total rate=60"
}
if($ScenePercent -ne 100){
    $scale='r\.ScreenPercentage = "'+$ScenePercent+'(?:\.0*)?"'
    if(!(Select-String -LiteralPath $log -Pattern $scale -Quiet)){throw "Check the requested scene percentage in $log"}
}
if($Mode -in 'PrismPhoto','PrismMeeting' -and !($LoadingProof -and $Motion)){
    if(!(Select-String -LiteralPath $log -SimpleMatch -Pattern 'KEPLER_UTILITY links=16 segments=218 sections=48' -Quiet)){
        throw 'Verify the district links and supports'
    }
    foreach($expected in '1 joints=15 faces=153234','2 joints=15 faces=153858','3 joints=15 faces=147906'){
        if(!(Select-String -LiteralPath $log -SimpleMatch -Pattern ("KEPLER_SUIT role="+$expected) -Quiet)){throw "Check field suit $expected"}
    }
}
if($MobilePreview -and $Mode -eq 'PrismPhoto'){
    $sides=@(Select-String -LiteralPath $log -Pattern 'KEPLER_ROOF (SiteQuarter\d+) detail=[1-9]' | ForEach-Object {$_.Matches[0].Groups[1].Value} | Sort-Object -Unique)
    if($sides.Count -ne 16){throw 'Incomplete map rendering data'}
    foreach($expected in 'PRISM_TERRAIN 167281 near / 42025 aerial','KEPLER_COOK faces=414806 interior=120153\b','KEPLER_STENCIL flight=1792'){
        if(!(Select-String -LiteralPath $log -Pattern $expected -Quiet)){throw "No $expected in $log"}
    }
}
Select-String -LiteralPath $log -Pattern 'PRISM_PLAY|PRISM_PASS|PRISM_PHASE|PRISM_STILL' |ForEach-Object {$_.Line}
