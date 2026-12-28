# Bake the real shipping geometry. Does not launch the editor or reserve a GPU.
param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community',
      [ValidateRange(1,64)][int]$Workers=4)
$ErrorActionPreference='Stop'
$base=Resolve-Path "$PSScriptRoot/../.."
Push-Location $base
try {
    New-Item -ItemType Directory -Force -Path Saved/Kepler | Out-Null
    Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
    & cl.exe /nologo /std:c++20 /permissive- /O2 /openmp /EHsc /W4 /utf-8 /Fo'Saved/Kepler/' /Fe'Saved/Kepler/OpticalFeed.exe' Art/Prism/OpticalFeed.cpp
    if($LASTEXITCODE){throw 'Lighting kernel compile failed'}
    $env:OMP_NUM_THREADS=$Workers
    Set-Location $base/Content/Geometry
    & "$base/Saved/Kepler/OpticalFeed.exe"
    if($LASTEXITCODE){throw 'Interior light bake failed'}
} finally { Pop-Location }
