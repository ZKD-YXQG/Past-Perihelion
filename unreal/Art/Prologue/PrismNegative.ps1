# A clean, resumable production negative. We use small blocks to leave a pause point for UE.
param(
    [Parameter(Mandatory)][string]$Root,
    [string]$Blender='F:/blender/blender.exe',
    [string]$List='foundry,weld,join,post,burn,stasis,shield,interrupt,sentience,disconnect,graze,corehit,coast,bowshock,strikeice',
    [int]$Quality=0,[int]$Block=180
)
$ErrorActionPreference='Stop'
$env:PP_PLATES=Join-Path $Root 'External'
$env:PP_FRAME_ROOT=Join-Path $Root 'Production'
$env:PP_RATE='60'
$film=Join-Path $env:PP_FRAME_ROOT '3840_60'
$frames=@{foundry=720;weld=540;burn=540;cryo=660;cathedral=480;rupture=360
          post=300;stasis=660;shield=420;interrupt=900;sentience=480;disconnect=360;graze=720;corehit=600;coast=600;bowshock=720;strikeice=600;join=240}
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
    $samples=if($Quality -eq 0){@{foundry=12;weld=15;burn=22;cryo=16;cathedral=18;rupture=16;post=15;stasis=17;shield=12;interrupt=14;sentience=16;disconnect=16;graze=10;corehit=15;coast=11;bowshock=15;strikeice=13}[$take]}else{$Quality}
    for($start=1;$start -le $frames[$take];$start+=$Block){
        $end=[Math]::Min($start+$Block-1,$frames[$take])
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
