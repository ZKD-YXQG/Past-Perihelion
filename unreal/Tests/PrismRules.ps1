param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot/..
New-Item -ItemType Directory -Force -Path Saved/PrismRules|Out-Null
Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
& cl.exe /nologo /std:c++20 /permissive- /O2 /EHsc /W4 /utf-8 /ISource/PastPerihelion /Fo'Saved/PrismRules/' /Fe'Saved/PrismRules/Tide.exe' Source/PastPerihelion/PrismTide.cpp Tests/PrismRules.cpp
if($LASTEXITCODE){throw 'Tide compile failed'}
& ./Saved/PrismRules/Tide.exe
if($LASTEXITCODE){throw 'Prism simulation test failed'}
