# Bake the real shipping geometry. Does not launch the editor or reserve a GPU.
param([string]$VS='C:/Program Files/Microsoft Visual Studio/2022/Community',
      [ValidateRange(1,64)][int]$Workers=4,[switch]$DistrictsOnly)
$ErrorActionPreference='Stop'
$base=Resolve-Path "$PSScriptRoot/../.."
Push-Location $base
try {
    New-Item -ItemType Directory -Force -Path Saved/Kepler | Out-Null
    Import-Module "$VS/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $VS -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -no_logo'
    & cl.exe /nologo /std:c++20 /permissive- /O2 /openmp /EHsc /W4 /utf-8 /Fo'Saved/Kepler/' /Fe'Saved/Kepler/Horizon.exe' Art/Prism/Horizon.cpp
    if($LASTEXITCODE){throw 'Horizon kernel compile failed'}
    $env:OMP_NUM_THREADS=$Workers
    Set-Location $base/Content/Geometry
    if(!$DistrictsOnly){
        & "$base/Saved/Kepler/Horizon.exe"
        if($LASTEXITCODE){throw 'Aerial visibility bake failed'}
    }
    & "$base/Saved/Kepler/Horizon.exe" --districts
    if($LASTEXITCODE){throw 'Survey camera bake failed'}
} finally { Pop-Location }
