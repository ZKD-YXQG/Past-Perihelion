param([ValidateSet('Win64','Android')][string]$Platform='Win64',[string]$Engine='H:\Unreal\UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$opts=@('BuildCookRun',"-project=$pwd/PastPerihelion.uproject","-platform=$Platform",'-clientconfig=Shipping','-build','-cook','-map=/Engine/Maps/Entry','-stage','-pak','-package','-archive',"-archivedirectory=$pwd/ReleaseBuild/0.0.2/$Platform",'-unattended','-noP4','-noUBTMakefiles')
if($Platform -eq 'Android'){$opts+='-cookflavor=ASTC'}
& "$Engine/Engine/Build/BatchFiles/RunUAT.bat" @opts
if($LASTEXITCODE){throw "$Platform packaging failed ($LASTEXITCODE)"}
