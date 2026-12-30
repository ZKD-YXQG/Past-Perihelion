param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community',[switch]$ExistingTools,[switch]$Diary)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot/..
New-Item -ItemType Directory -Force -Path Saved/PrismRules|Out-Null
if(!$ExistingTools){
    Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
}
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Meridian.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Tests/MeridianSim.cpp
if($LASTEXITCODE){throw 'Meridian compile failed'}
& ./Saved/PrismRules/Meridian.exe
if($LASTEXITCODE){throw 'Meridian simulation test failed'}
if($Diary){
    & ./Saved/PrismRules/Meridian.exe --diary
    if($LASTEXITCODE){throw 'Long-run state regression failed'}
}
