param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community',[switch]$ExistingTools)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/../.."
New-Item -ItemType Directory -Force -Path Saved/ZenithIn|Out-Null
if(!$ExistingTools){
    Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
}
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/ZenithIn/' /Fe'Saved/ZenithIn/Hydrograph.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Art/Zenith/Hydrograph.cpp
if($LASTEXITCODE){throw 'Chart compile failed'}
& ./Saved/ZenithIn/Hydrograph.exe Saved/ZenithIn
if($LASTEXITCODE){throw 'Survey failed'}
