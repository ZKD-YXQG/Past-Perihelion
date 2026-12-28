param([Parameter(Mandatory)][string]$Root,[string]$Engine='H:/Unreal/UE_5.8',[string]$FFmpeg='ffmpeg',[switch]$ShadersOnly,[switch]$HomeOnly,[switch]$CabinOnly)
$ErrorActionPreference='Stop'
Set-Location (Resolve-Path "$PSScriptRoot/../..")
$out=Join-Path $pwd 'Saved/PrismIn'
New-Item -ItemType Directory -Force -Path $out|Out-Null
if(([int]$HomeOnly.IsPresent+[int]$ShadersOnly.IsPresent+[int]$CabinOnly.IsPresent) -gt 1){throw 'Select one import operation'}
$env:PP_CABIN_ONLY=[int]$CabinOnly.IsPresent
$env:PP_HOME_ONLY=[int]$HomeOnly.IsPresent
if($HomeOnly){
    Copy-Item -LiteralPath "$Root/Proof/marquee_54.jpg" -Destination (Join-Path $out T_P7_Home.jpg) -Force
}elseif(!$ShadersOnly -and !$CabinOnly){
    foreach($name in 'daymap','nightmap','clouds'){
        $infile=Join-Path $Root "External/8k_earth_$name.jpg"
        & $FFmpeg -loglevel error -y -i $infile -vf "scale=4096:2048:flags=lanczos" -q:v 1 -frames:v 1 (Join-Path $out "T_P7_$name.jpg")
        if($LASTEXITCODE){throw "Invalid map $name"}
    }
    & $FFmpeg -loglevel error -y -apply_trc iec61966_2_1 -i Saved/Reel/Belt.exr -vf "scale=4096:2048:flags=area,format=rgb24" -frames:v 1 (Join-Path $out 'T_P7_Stars.png')
    if($LASTEXITCODE){throw 'Star atlas conversion failed'}
    foreach($pair in (@(1,'Engineer'),@(61,'Geology'),@(121,'Flight'))){
        $file=Join-Path $Root ('Proof/officers_'+$pair[0]+'.jpg')
        Copy-Item -LiteralPath $file -Destination (Join-Path $out ('T_P7_'+$pair[1]+'.jpg')) -Force
    }
    Copy-Item -LiteralPath "$Root/Proof/marquee_54.jpg" -Destination (Join-Path $out T_P7_Home.jpg) -Force
}
$env:PP_SKIP_IMAGES=[int]($ShadersOnly.IsPresent -or $CabinOnly.IsPresent)
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$PSScriptRoot/Import.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -NullRHI "-abslog=$pwd/prism-materials.log"
if($LASTEXITCODE -or !(Select-String -Path 'prism-materials.log' -SimpleMatch 'PRISM_IMPORT_OK' -Quiet)){throw 'Prism material build failed'}
Write-Output 'PRISM_IMPORT_OK'
