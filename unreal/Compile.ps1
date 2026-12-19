param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
& "$Engine/Engine/Build/BatchFiles/Build.bat" PastPerihelionEditor Win64 Development "-Project=$pwd/PastPerihelion.uproject" -WaitMutex -NoUBA -NoUBTMakefiles -MaxParallelActions=3
if($LASTEXITCODE){throw 'Build failed'}
