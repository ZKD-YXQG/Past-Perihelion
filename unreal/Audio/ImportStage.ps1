param([Parameter(Mandatory)][string]$Mix,[string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path "$PSScriptRoot/..")
$env:PP_AUDIO_EDIT=(New-Item -ItemType Directory -Force -Path "$pwd/Saved/OrbitalSound").FullName
$files=Get-ChildItem -LiteralPath "$Mix/UE" -File -Filter '*.wav'
if($files.Count -ne 89){throw "Incomplete sound edit"}
$files|Copy-Item -Destination $env:PP_AUDIO_EDIT -Force
Copy-Item -LiteralPath "$Mix/UE/index.json" -Destination $env:PP_AUDIO_EDIT -Force
$log="$pwd/Saved/OrbitalImport.log"
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$PSScriptRoot/ImportStage.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI "-abslog=$log" | Out-Null
if($LASTEXITCODE -or !(Select-String -LiteralPath $log -SimpleMatch 'PRISM_AUDIO_REPLACED' -Quiet)){throw 'Inspect Saved/OrbitalImport.log'}
'PRISM_AUDIO_REPLACED'
