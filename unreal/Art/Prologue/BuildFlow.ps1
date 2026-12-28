# Build only the project's own CPU solver. OpenVDB is provided by Blender.
param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community')
$ErrorActionPreference='Stop'
$unreal=Resolve-Path "$PSScriptRoot/../.."
Push-Location $unreal
try {
    New-Item -ItemType Directory -Force -Path Saved/Kepler | Out-Null
    Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
    & cl.exe /nologo /std:c++20 /permissive- /O2 /openmp /arch:AVX2 /EHsc /W4 /utf-8 /LD /Fo'Saved/Kepler/' /Fe'Saved/Kepler/Flow.dll' Art/Prologue/Flow.cpp /link /IMPLIB:Saved/Kepler/Flow.lib
    if($LASTEXITCODE){throw 'Kepler volume kernel compilation failed'}
    & cl.exe /nologo /std:c++20 /permissive- /O2 /openmp /arch:AVX2 /EHsc /W4 /utf-8 /LD /Fo'Saved/Kepler/' /Fe'Saved/Kepler/Weather.dll' Art/Prologue/Weather.cpp /link /IMPLIB:Saved/Kepler/Weather.lib
    if($LASTEXITCODE){throw 'Kepler weather kernel compilation failed'}
} finally {Pop-Location}
