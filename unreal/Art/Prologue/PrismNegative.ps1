# A clean, resumable production negative. We use small blocks to leave a pause point for UE.
param(
    [Parameter(Mandatory)][string]$Root,
    [string]$Blender='F:/blender/blender.exe',
    [string]$List='foundry,weld,join,bootstrap,genesis,post,burn,crossing,vault,stasis,limb,wake,shield,interrupt,sentience,nova,flash,failure,disconnect,graze,corehit,coast,bowshock,strikeice,hush,pulse',
    [ValidateRange(0,4096)][int]$Quality=0,[ValidateRange(1,1200)][int]$Block=180,
    [switch]$UsedWeldOnly
)
$ErrorActionPreference='Stop'
$env:PP_PLATES=Join-Path $Root 'External'
$env:PP_FRAME_ROOT=Join-Path $Root 'Production'
$env:PP_RATE='60'
$film=Join-Path $env:PP_FRAME_ROOT '3840_60'
$frames=@{crossing=780;vault=840;limb=900;wake=900;nova=420;flash=180;failure=600;hush=660;pulse=480
          foundry=720;weld=540;burn=540;cryo=660;cathedral=480;rupture=360
          bootstrap=360;genesis=420;post=300;stasis=660;shield=420;interrupt=900;sentience=480;disconnect=360;graze=720;corehit=600;coast=600;bowshock=720;strikeice=600;join=240}
function Get-FrameState([string]$name){
    if(!(Test-Path -LiteralPath $name -PathType Leaf)){return $false}
    $stream=[System.IO.File]::OpenRead($name)
    try{
        if($stream.Length -lt 45000){return $false}
        [void]$stream.Seek(-2,'End')
        return ($stream.ReadByte() -eq 255 -and $stream.ReadByte() -eq 217)
    }finally{$stream.Dispose()}
}
foreach($take in $List.Split(',')){
    if(!$frames.ContainsKey($take)){throw "Unknown take $take"}
    $negative=Join-Path $film $take
    if($take -eq 'join'){
        # Source in 00:03.000, source out 00:07.000 (exclusive).
        New-Item -ItemType Directory -Force -Path $negative | Out-Null
        foreach($i in 1..240){
            $before=Join-Path "$film/weld" ('{0:D4}.jpg' -f (180+$i))
            $after=Join-Path $negative ('{0:D4}.jpg' -f $i)
            if(!(Get-FrameState $before)){throw "Render weld first, missing $before"}
            if(!(Test-Path -LiteralPath $after)){Copy-Item -LiteralPath $before -Destination $after}
            if((Get-FileHash -LiteralPath $after).Hash -ne (Get-FileHash -LiteralPath $before).Hash){throw "Stale splice $after"}
        }
        Write-Output "$(Get-Date -Format o) / join / CHECKED"
        continue
    }
    $samples=if($Quality -eq 0){@{
        foundry=16;weld=18;burn=22;cryo=16;cathedral=18;rupture=16;bootstrap=15;genesis=16;post=16;stasis=20;shield=15;interrupt=16
        sentience=16;disconnect=16;graze=13;corehit=16;coast=14;bowshock=17;strikeice=15
        crossing=20;vault=19;limb=12;wake=13;nova=13;flash=16;failure=16;hush=13;pulse=18
    }[$take]}else{$Quality}
    if(!$samples){throw "No sample count for $take"}
    $first=1;$last=$frames[$take]
    if($UsedWeldOnly -and $take -eq 'weld'){$first=181;$last=420}
    for($start=$first;$start -le $last;$start+=$Block){
        $end=[Math]::Min($start+$Block-1,$last)
        $missing=$false
        foreach($i in $start..$end){
            $image=Join-Path $negative ('{0:D4}.jpg' -f $i)
            if(!(Get-FrameState $image)){
                $missing=$true
                if(Test-Path -LiteralPath $image -PathType Leaf){throw "Incomplete frame $image. Inspect before resuming."}
            }
        }
        if(!$missing){continue}
        if(Test-Path -LiteralPath "$film/PAUSE"){Write-Output 'Paused by artist.';exit 0}
        Write-Output "$(Get-Date -Format o) / $take / $start .. $end"
        & $Blender -b --factory-startup --disable-autoexec -t 6 --python-exit-code 1 -P "$PSScriptRoot/Camera.py" -- $take 3840 $samples ("native={0}:{1}" -f $start,$end)
        if($LASTEXITCODE){throw "Blender exited with $LASTEXITCODE"}
        foreach($i in $start..$end){
            $image=Join-Path $negative ('{0:D4}.jpg' -f $i)
            if(!(Get-FrameState $image)){throw "Capture interrupted: $image"}
        }
    }
    Write-Output "$(Get-Date -Format o) / $take / CHECKED"
}
