param([ValidateSet('Win64','Android')][string]$Platform='Win64',
      [string]$Engine='H:\Unreal\UE_5.8',[switch]$RequireMaster,[switch]$HDOnly,[switch]$Study)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$release='ReleaseBuild/0.1.1'
if($Study){
    $HDOnly=$true
    $release='ReleaseBuild/0.1.1-Systems'
}
$reels=@('Yard','Berth','Approach','Front','Strike','Land')
$master=Join-Path $PSScriptRoot 'Saved/KeplerReels'
$compact=@('Vigil.mp4')+@($reels|ForEach-Object {$_+'_HD.mp4'})
foreach($clip in $compact){
    if(!(Test-Path -LiteralPath "Content/Movies/$clip" -PathType Leaf)){throw "Missing clip $clip. Restore the tracked HD reels before cooking. See Audio/README.md."}
}
$missing=@($reels|Where-Object {!(Test-Path -LiteralPath "$master/$($_)_4K.mp4" -PathType Leaf)})
if($RequireMaster -and ($HDOnly -or $Platform -ne 'Win64' -or $missing.Count)){throw "Missing Win64 masters: $missing"}
# Include source notices on platforms without a directory beside the executable.
$notices=Join-Path $PSScriptRoot 'Content/Typography'
Copy-Item -LiteralPath 'NOTICE.txt','../LICENSES/MIT.txt' -Destination $notices -Force
$opts=@('BuildCookRun',"-project=$pwd/PastPerihelion.uproject","-platform=$Platform",'-clientconfig=Shipping','-build','-cook','-map=/Engine/Maps/Entry','-stage','-pak','-package','-archive',"-archivedirectory=$pwd/$release/$Platform",'-unattended','-noP4','-noUBTMakefiles')
if($Platform -eq 'Android'){$opts+='-cookflavor=ASTC'}
& "$Engine/Engine/Build/BatchFiles/RunUAT.bat" @opts
if($LASTEXITCODE){throw "$Platform packaging failed ($LASTEXITCODE)"}
if($Platform -eq 'Win64'){
    $movies=Join-Path $PSScriptRoot "$release/Win64/PastPerihelion/Content/Movies"
    foreach($clip in $compact){
        $path=Join-Path $movies $clip
        if((Get-FileHash -LiteralPath "Content/Movies/$clip").Hash -ne (Get-FileHash -LiteralPath $path).Hash){throw "Bad movie $clip"}
    }
    if(!$HDOnly -and !$missing.Count){
        foreach($item in $reels){
            $leaf=$item+'_4K.mp4'
            $expected=(Get-FileHash -LiteralPath "$master/$leaf").Hash
            if((Test-Path -LiteralPath "$movies/$leaf" -PathType Leaf) -and $expected -eq (Get-FileHash -LiteralPath "$movies/$leaf").Hash){continue}
            Copy-Item -LiteralPath "$master/$leaf" -Destination $movies -Force
            if($expected -ne (Get-FileHash -LiteralPath "$movies/$leaf").Hash){throw "Check UHD master $leaf"}
        }
    }elseif(Get-ChildItem -LiteralPath $movies -Filter '*_4K.mp4'){
        throw 'Mixed build. Use a fresh archive directory for an HD-only build.'
    }
}
