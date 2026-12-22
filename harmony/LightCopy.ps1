#requires -Version 7.0
# Apply the emergency-light material layer in a throwaway content project.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Project,[Parameter(Mandatory)][string]$Editor)
$ErrorActionPreference='Stop'
$game=Split-Path -Parent (Resolve-Path -LiteralPath $Project).Path
$src=(Resolve-Path "$PSScriptRoot/../unreal").Path
if($game -eq $src -or !(Test-Path "$game/Source/PPAudioOHOS/PPAudioOHOS.Build.cs")){
    throw 'Use the OHOS project copy after AttachSound'
}
$room=Join-Path (Split-Path -Parent $game) 'ArtRoom'
$root="$room/Content/FirstLight"
if(Test-Path $room){throw 'An ArtRoom already exists. Choose another fresh workspace.'}
[void][IO.Directory]::CreateDirectory($root)
$obj=@{FileVersion=3; EngineAssociation='5.8'; Category='Materials'; Plugins=@(
    @{Name='PythonScriptPlugin';Enabled=$true},@{Name='EditorScriptingUtilities';Enabled=$true}
)}
$obj |ConvertTo-Json -Depth 5|Set-Content -LiteralPath "$room/ArtRoom.uproject" -Encoding utf8
Get-ChildItem "$src/Content/FirstLight" -Filter '*.uasset' -File|ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination $root
}
$script=Join-Path $PSScriptRoot 'PrepareLighting.py'
$record="$room/lighting.log"
& $Editor "$room/ArtRoom.uproject" -run=pythonscript "-script=$script" -unattended -nop4 -nosound -nullrhi -NoSplash "-abslog=$record" |Out-Null
if($LASTEXITCODE){throw 'Material authoring failed'}
$targets='MF_Alloy','MF_Hull','MF_Deck','M_RiftHull','M_Watch'
foreach($name in $targets){
    if(!(Select-String -LiteralPath $record -SimpleMatch "PP_EMERGENCY_OK $name" -Quiet)){throw "Check $name"}
}
foreach($name in $targets){
    Copy-Item -LiteralPath "$root/$name.uasset" -Destination "$game/Content/FirstLight/$name.uasset" -Force
}
Write-Output 'OHOS_LIGHTS_READY'
