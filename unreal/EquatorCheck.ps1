param([string]$Engine='H:/Unreal/UE_5.8',[switch]$Screens,[int]$Width=1440,[int]$Height=810)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$log="$pwd/Saved/EquatorCheck-$Width.log"
$opts=@("$pwd/PastPerihelion.uproject",'-game','-EquatorCheck','-PPChinese','-unattended','-NoSound','-NoSplash','-NoP4','-NoVSync','-NoScreenMessages','-windowed','-UseFixedTimeStep','-FPS=30',"-abslog=$log")
if($Screens){$opts+=@('-RenderOffscreen','-ForceRes',"-ResX=$Width","-ResY=$Height",'-ExecCmds=t.MaxFPS 25,r.ScreenPercentage 95,r.Streaming.PoolSize 570')}else{$opts+='-nullrhi'}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @opts|Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -Pattern 'EQUATOR_PASS' -Quiet)){throw 'Equator regression failed'}
Select-String -LiteralPath $log -Pattern 'EQUATOR_TURN|EQUATOR_PASS'|ForEach-Object {$_.Line}
