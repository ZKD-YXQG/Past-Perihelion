# SPDX-License-Identifier: MIT
param([string]$Studio,[string]$Archive,[string]$List='limb,nova,graze,coast',
[string]$Blender='F:/blender/blender.exe',[int]$Width=1920,[string]$Proof,[int]$Quality=0,[int]$Block=240)
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$env:PP_PLATES="$Archive/External"
$env:PP_VOLUME_ROOT="$Archive/Volumes"
$env:PP_FRAME_ROOT="$Studio/Frames"
$env:PP_PREVIEW_ROOT="$Studio/Work"
$env:PP_RATE='60'
$env:PP_STUDY=$Studio
$env:OPENBLAS_NUM_THREADS='1'
$times=py -3.14 -c "import sys,json;sys.path.insert(0,'Art/Prologue');from FrameCut import span9;print(json.dumps(span9))"|ConvertFrom-Json -AsHashtable
$root="$Studio/Frames/$($Width)_60"
foreach($key in $List.Split(',')){
    if(!$times.ContainsKey($key)){throw 'Unknown shot'}
    $n=$times[$key]*60
    $samples=if($Quality){$Quality}elseif($key -in 'crossing','vault','stasis'){9}elseif($key -eq 'assembly'){7}else{6}
    $args9=@('-b','--factory-startup','--disable-autoexec','--offline-mode','-t','5','--python-exit-code','8','-P','Art/Prologue/Expose.py','--',$key,$Width,$samples)
    if($Proof){
        & $Blender @args9 $Proof
        if($LASTEXITCODE){throw "Review $key"}
        continue
    }
    for($i=1;$i -le $n;$i+=$Block){
        if((Test-Path -LiteralPath "$Studio/Frames/PAUSE") -or (Test-Path -LiteralPath "$root/$key/PAUSE")){
            throw "Paused before $key frame $i. Resume when ready."
        }
        $end=[math]::Min($i+$Block-1,$n)
        $missing=@($i..$end|Where-Object {!(Test-Path -LiteralPath ("$root/$key/{0:D4}.jpg" -f $_))})
        if(!$missing.Count){continue}
        & $Blender @args9 ("take{0}:{1}" -f $i,$end)
        if($LASTEXITCODE){throw "Inspect $key $i"}
        if((Test-Path -LiteralPath "$Studio/Frames/PAUSE") -or (Test-Path -LiteralPath "$root/$key/PAUSE")){
            throw "Paused during $key. Completed frames are safe."
        }
        foreach($j in $i..$end){
            $file=("$root/$key/{0:D4}.jpg" -f $j)
            $st=[IO.File]::OpenRead($file)
            try{[void]$st.Seek(-2,2);if($st.Length -lt 15000 -or $st.ReadByte() -ne 255 -or $st.ReadByte() -ne 217){throw "Incomplete $key $j"}}finally{$st.Dispose()}
        }
    }
    "NEGATIVE_OK $key $n"
}
