param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force Saved/Screenshots|Out-Null
./Compile.ps1 -Engine $Engine
 & "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -game -SignalCheck -RenderOffscreen -NoSplash -unattended -AudioMixer -NoP4 -ForceRes -ResX=1440 -ResY=810 -windowed '-ExecCmds=t.MaxFPS 35' "-abslog=$pwd/signal.log" |Out-Null
if($LASTEXITCODE -or @(Select-String "SIGNAL_PASS" signal.log).Count -ne 3){throw "Route check failed"}
