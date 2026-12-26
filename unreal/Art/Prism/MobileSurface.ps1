param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path "$PSScriptRoot/../..")
$log="$pwd/Saved/TabletSurface.log"
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$PSScriptRoot/MobileSurface.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI "-abslog=$log" | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'PRISM_SURVEY_ICE_OK' -Quiet)){throw 'Inspect Saved/TabletSurface.log'}
'PRISM_SURVEY_ICE_OK'
