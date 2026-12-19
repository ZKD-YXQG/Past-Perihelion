param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./Compile.ps1 -Engine $Engine
if(Test-Path -LiteralPath 'Saved/VisorQA.wav'){
    Rename-Item -LiteralPath 'Saved/VisorQA.wav' -NewName "VisorQA-$((Get-Date).ToString('yyyyMMdd-HHmmssfff')).wav"
}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -game -AcousticCheck -RenderOffscreen -NoSplash -unattended -AudioMixer -NoP4 -ForceRes -ResX=960 -ResY=540 -windowed '-ExecCmds=t.MaxFPS 45' "-abslog=$pwd/fieldaudio.log" |Out-Null
if($LASTEXITCODE){throw 'Submix capture failed'}
py -3 Audio/check_field.py
if($LASTEXITCODE){throw 'Check the stereo mixer, listener and hatch'}
