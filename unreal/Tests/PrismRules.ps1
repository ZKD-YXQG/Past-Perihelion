param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot/..
New-Item -ItemType Directory -Force -Path Saved/PrismRules|Out-Null
Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Tide.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Tests/PrismRules.cpp
if($LASTEXITCODE){throw 'Tide compile failed'}
& ./Saved/PrismRules/Tide.exe
if($LASTEXITCODE){throw 'Prism simulation test failed'}
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Map.exe' Tests/KeplerMap.cpp
if($LASTEXITCODE){throw 'Map compile failed'}
& ./Saved/PrismRules/Map.exe
if($LASTEXITCODE){throw 'Site label test failed'}
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Motion.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Tests/PrismManeuver.cpp
if($LASTEXITCODE){throw 'Motion compile failed'}
& ./Saved/PrismRules/Motion.exe
if($LASTEXITCODE){throw 'Motion reference test failed'}
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Echo.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Tests/EchoRules.cpp
if($LASTEXITCODE){throw 'Echo compile failed'}
& ./Saved/PrismRules/Echo.exe
if($LASTEXITCODE){throw 'Receiver simulation failed'}

& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Relay.exe' Source/PastPerihelion/PrismTide.cpp Source/PastPerihelion/MeridianRules.cpp Source/PastPerihelion/MeridianMotion.cpp Tests/RelayRules.cpp
if($LASTEXITCODE){throw 'Relay compile failed'}
& ./Saved/PrismRules/Relay.exe
if($LASTEXITCODE){throw 'Relay control failed'}
& ./Tests/MeridianRules.ps1 -ExistingTools
if($LASTEXITCODE){throw 'Meridian test failed'}
