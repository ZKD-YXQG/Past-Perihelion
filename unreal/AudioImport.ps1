param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$ue="$Engine/Engine"
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -run=pythonscript "-script=$pwd/Audio/import_waves.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -nullrhi "-abslog=$pwd/wavesimport.log"
if($LASTEXITCODE){throw 'Import failed'}
