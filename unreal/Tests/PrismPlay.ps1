param([ValidateSet('PrismPhoto','PrismCheck','PrismMedia','PrismRoute','PrismTouch','PrismWatch','PrismTransport','PrismStereo','PrismBook')][string]$Mode='PrismCheck',
[string]$Engine='H:/Unreal/UE_5.8',[int]$Width=1600,[int]$Height=900,
[string]$Gallery='Screen',[switch]$English,[switch]$Compact,[switch]$Audio,[switch]$Pair,[switch]$MobilePreview,
[ValidateSet(30,60)][int]$MediaRate=30)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot/..
$log="$pwd/Saved/$Gallery.log"
$cmd=@("$pwd/PastPerihelion.uproject",'-game',("-"+$Mode),("-Gallery="+$Gallery),'-unattended','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages','-windowed',
       '-NoSteam','-NoLiveCoding',"-abslog=$log")
if($English){$cmd+='-PPEnglish'}else{$cmd+='-PPChinese'}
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
if($Mode -in 'PrismTouch','PrismTransport','PrismStereo','PrismBook'){$cmd+='-PrismPhoto'}
if($Mode -eq 'PrismWatch'){$cmd+='-PrismCheck';if($Pair){$cmd+='-PrismPair'}}
if($Mode -in 'PrismCheck','PrismRoute','PrismWatch'){$cmd+=@('-nullrhi','-UseFixedTimeStep','-FPS=30')}
else{
    $cap=if($Mode -eq 'PrismMedia'){$MediaRate}else{30}
    $cmd+=@('-RenderOffscreen','-ForceRes',"-ResX=$Width","-ResY=$Height","-ExecCmds=t.MaxFPS $cap,r.ScreenPercentage 100,r.Streaming.PoolSize 625")
    if($Mode -notin 'PrismMedia','PrismTransport','PrismStereo'){$cmd+=@('-UseFixedTimeStep','-FPS=30')}
}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @cmd | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'PRISM_PASS' -Quiet)){throw "Prism verification failed. Inspect $log"}
Select-String -LiteralPath $log -Pattern 'PRISM_PLAY|PRISM_PASS|PRISM_PHASE|PRISM_STILL' |ForEach-Object {$_.Line}
