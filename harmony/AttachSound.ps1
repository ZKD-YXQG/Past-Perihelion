#requires -Version 7
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Project)
$ErrorActionPreference='Stop'
$path=(Resolve-Path -LiteralPath $Project).Path
$game=Split-Path -Parent $path
if($path -eq (Resolve-Path "$PSScriptRoot/../unreal/PastPerihelion.uproject").Path){throw 'Use a dedicated OHOS build copy.'}
$obj=Get-Content $path -Raw | ConvertFrom-Json
if(!(Test-Path "$game/Source/PastPerihelion.Target.cs") -or $obj.Modules[0].Name -ne 'PastPerihelion'){throw 'Expected OHOS project copy'}
$dir="$game/Source/PPAudioOHOS"
New-Item -ItemType Directory -Force "$dir/Private","$game/Config/OHOS" |Out-Null
Copy-Item -LiteralPath "$PSScriptRoot/Native/PPAudioOHOS/PPAudioOHOS.Build.cs" -Destination $dir -Force
Copy-Item -LiteralPath "$PSScriptRoot/Native/PPAudioOHOS/Private/Output.cpp" -Destination "$dir/Private" -Force
if($obj.Modules.Name -notcontains 'PPAudioOHOS'){
    $obj.Modules+=([ordered]@{Name='PPAudioOHOS';Type='Runtime';LoadingPhase='PreDefault';PlatformAllowList=@('OHOS')})
    $obj|ConvertTo-Json -Depth 20|Set-Content -LiteralPath $path -Encoding utf8
}
foreach($config in @("$game/Config/DefaultEngine.ini","$game/Config/OHOS/OHOSEngine.ini")){
    if(!(Test-Path $config) -or !(Select-String -Path $config -SimpleMatch 'AudioMixerModuleName=PPAudioOHOS' -Quiet)){
        Add-Content -LiteralPath $config -Value "`n[Audio]`nAudioMixerModuleName=PPAudioOHOS" -Encoding utf8
    }
}
Write-Output "Native stereo renderer staged"
