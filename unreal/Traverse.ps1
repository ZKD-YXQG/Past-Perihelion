param([string]$Engine='H:/Unreal/UE_5.8',[int[]]$Routes=@(3,2,1,4))
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./Compile.ps1 -Engine $Engine
$editor="$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
foreach($route in $Routes){
    $out="$pwd/Hike$route.log"
    $branch=$route
    $options=@()
    if($route -eq 4){$branch=3;$options+='-FemalePilot'}
    & $editor "$pwd/PastPerihelion.uproject" -game -TraverseCheck -UseFixedTimeStep -FPS=30 "-WalkRoute=$branch" @options -nullrhi -unattended -NoSound -NoSplash -NoP4 -NoVSync -NoScreenMessages -Windowed -ResX=640 -ResY=360 "-abslog=$out" | Out-Null
    if($LASTEXITCODE -or !(Select-String -LiteralPath $out -Pattern "TRAVERSE_PASS" -Quiet)){throw "Walk $route failed"}
    foreach($marker in 'SALVAGE_PASS','RIFT_CHAOS Track released=17 simulating=17','WATCH_PASS'){
        if(!(Select-String -LiteralPath $out -SimpleMatch -Pattern $marker -Quiet)){throw "Walk $route missed $marker"}
    }
    Select-String -LiteralPath $out -Pattern "TRAVERSE_PASS"
}
