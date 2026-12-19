param([string]$Engine='H:/Unreal/UE_5.8',[int[]]$Routes=@(3,2,1))
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./Compile.ps1 -Engine $Engine
$editor="$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
foreach($route in $Routes){
    $out="$pwd/Hike$route.log"
    & $editor "$pwd/PastPerihelion.uproject" -game -TraverseCheck -UseFixedTimeStep -FPS=30 "-WalkRoute=$route" -nullrhi -unattended -NoSound -NoSplash -NoP4 -NoVSync -NoScreenMessages -Windowed -ResX=640 -ResY=360 "-abslog=$out" | Out-Null
    if($LASTEXITCODE -or !(Select-String -LiteralPath $out -Pattern "TRAVERSE_PASS" -Quiet)){throw "Walk $route failed"}
    Select-String -LiteralPath $out -Pattern "TRAVERSE_PASS"
}
