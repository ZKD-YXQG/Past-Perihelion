param([Parameter(Mandatory)][string]$Root,[string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path "$PSScriptRoot/..")
$env:PP_MIX=(New-Item -ItemType Directory -Force -Path "$pwd/Saved/PrismMix").FullName
Get-ChildItem -LiteralPath "$Root/Music/UE" -File -Filter 'P7_*.wav'|Copy-Item -Destination $env:PP_MIX -Force
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$PSScriptRoot/ImportPrism.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI "-abslog=$pwd/prism-audio.log"
if($LASTEXITCODE -or !(Select-String -Path 'prism-audio.log' -SimpleMatch 'PRISM_AUDIO_OK' -Quiet)){throw 'Prism audio import failed'}
Write-Output 'PRISM_AUDIO_OK'
