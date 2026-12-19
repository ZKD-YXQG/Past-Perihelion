param([string]$Engine='H:/Unreal/UE_5.8',[string]$Blender='F:/blender/blender.exe')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
if(Test-Path -LiteralPath "$PSScriptRoot/Saved/Sequence"){
    Rename-Item -LiteralPath "$PSScriptRoot/Saved/Sequence" -NewName "PreviousSequence-$((Get-Date).ToString('yyyyMMdd-HHmmssfff'))"
}
New-Item -ItemType Directory -Force Saved/Sequence|Out-Null
./Compile.ps1 -Engine $Engine
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -game -RecordDescent -RenderOffscreen -NoSplash -unattended -NoSound -NoP4 -ForceRes -UseFixedTimeStep -FPS=24 -ResX=1920 -ResY=1080 -windowed "-abslog=$pwd/sequence.log" |Out-Null
if($LASTEXITCODE){throw 'Render failed'}
& $Blender -b --factory-startup -t 6 --python-exit-code 1 -P Art/Sequence.py
if($LASTEXITCODE){throw 'Encoding failed'}
