#requires -Version 7.0
# A self-test of a Windows build. Runs its own offscreen render and creates
# a fresh profile. No keyboard events, real save slots, desktop or mic access.
[CmdletBinding()]
param([string]$Root="$PSScriptRoot/../ReleaseBuild/0.1.2/Win64",
      [string]$Engine,[switch]$Compact,[switch]$English,[switch]$RequireMaster)
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/.."
if($Compact -and $RequireMaster){throw 'Choose HD or master verification'}
$work=New-Item -ItemType Directory -Path (Join-Path $pwd ('Saved/Check-'+[guid]::NewGuid().ToString('N')))
$path=$work.FullName.Replace('\','/')
"PROFILE $path"
$args7=@('-game','-PPVerifyInstall','-RenderOffscreen',('-UserDir="'+$path+'/"'),'-NoSound','-unattended','-NoSplash',
    '-NoSteam','-NoP4','-NoVSync','-NoScreenMessages','-NoLiveCoding','-windowed','-ForceRes','-ResX=1366','-ResY=768')
if($Compact){$args7+='-PPCompact'}
if($English){$args7+='-PPEnglish'}else{$args7+='-PPChinese'}
if($Engine){
    $bin=(Resolve-Path -LiteralPath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
    $args7=@(('"'+(Resolve-Path PastPerihelion.uproject).Path+'"'))+$args7+@('-abslog="'+$path+'/Probe.log"')
}else{
    $bin=(Resolve-Path -LiteralPath "$Root/PastPerihelion.exe").Path
}
$task=Start-Process -FilePath $bin -WindowStyle Hidden -ArgumentList $args7 -PassThru
if(!$task.WaitForExit(284000)){
    # The unique process object belongs exclusively to this check.
    $task.CloseMainWindow()|Out-Null
    if(!$task.WaitForExit(12000)){$task.Kill($true)}
    throw 'Offscreen test timed out'
}
$r=@(Get-ChildItem -LiteralPath $path -Filter 'Check.txt' -File -Recurse|Where-Object {$_.Directory.Name -eq 'Install012'})
if($r.Count -ne 1){throw "Install report not found. Exit $($task.ExitCode)"}
$report=Get-Content $r[0].FullName
$report
if($task.ExitCode -ne 0 -or $report[-1] -ne 'INSTALL_OK step=22'){
    $labels=@('Menu','Yard','Ranging','Pressure','Main','Trim','Deflection','Breathing','Pilotage','Berth','Approach','Front','LastBurn','Strike','Reserve','LastSeconds','Land','Diagnostics','Survivors','Unseen','Acquired','Lost')
    if($report[-1] -match 'step=([0-9]+)' -and [int]$Matches[1] -lt $labels.Count){
        throw "Runtime check failed at $($labels[[int]$Matches[1]])"
    }
    throw 'Runtime check failed'
}
foreach($craft in 0,1,2){
    if($report -notcontains "VIEWPORT_OK frame=$craft alt=1 centre=1 chart=1"){throw "Missing viewport input for craft $craft"}
}
if(!($report -match '^ZENITH_OK air=1 charts=6 sky=2$')){throw 'Missing Zenith chart and atmosphere bindings'}
if(@($report|Where-Object {$_ -match '^ASSETS_OK textures=[1-9][0-9]* materials=[1-9][0-9]*$'}).Count -ne 1){throw 'Missing asset verification'}
if(@($report|Where-Object {$_ -like '*TEST_OK system=*'}).Count -ne 5){throw 'Missing inspection views'}
if(@($report|Where-Object {$_ -like '*RESERVE_OK*'}).Count -ne 2 -or !($report -like 'CUTOFF_OK*')){throw 'No reserve timing proof'}
if($report -notcontains 'ECHO_OK clips=19'){throw 'Missing cooked signals'}
if(@($report|Where-Object {$_ -like '*audio=1*'}).Count -ne 6){throw 'Missing audio track'}
if($Compact -and @($report|Where-Object {$_ -like '*1920x804*'}).Count -ne 6){throw 'Missing HD'}
if($RequireMaster -and @($report|Where-Object {$_ -like '*3840x1608*'}).Count -ne 6){throw 'Missing 4K'}
if(Get-ChildItem -LiteralPath $path -Recurse -File -Filter '*.sav'){throw 'Unexpected game save'}
Add-Type -AssemblyName System.Drawing
if(@($report|Where-Object {$_ -like 'WORKS_OK layer=*'}).Count -ne 3){throw 'Check the loaded 3D ship catalogue'}
if(@($report|Where-Object {$_ -like 'ROOM_OK circuit=*'}).Count -ne 3){throw 'Check the power and ventilation cutaway'}
foreach($marker in @(' ranging$',' unknown$',' camera$',' stored=[1-9]')) {
    if(!($report -match $marker)){throw "Missing receiver stage $marker"}
}
if($report -notcontains 'MERIDIAN_AUDIO_OK layers=19'){throw 'Missing cooked orchestra or field recordings'}
if(@($report|Where-Object {$_ -like 'SHORE_OK*'}).Count -ne 8 -or $report -notcontains 'FLEET_OK live handoff'){throw 'Missing coastal scenes or fleet handoff'}
if(@($report|Where-Object {$_ -like 'AIR_OK*'}).Count -ne 4){throw 'Missing cooked approach phases'}
for($n=0;$n -lt 40;++$n){
    $name=if($n -lt 22){'Frame-{0:d2}.png' -f $n}elseif($n -lt 28){'Plate-{0:d2}.png' -f ($n-21)}elseif($n -lt 36){'Shore-{0:d2}.png' -f ($n-28)}else{'Air-{0:d2}.png' -f ($n-35)}
    $picture=Join-Path $r[0].DirectoryName $name
    $full=[Drawing.Image]::FromFile($picture)
    try{
        if($full.Width -lt 1024 -or $full.Height -lt 550){throw "Small viewport $n"}
        $sample=[Drawing.Bitmap]::new($full,102,58)
        try{
            $colors=[Collections.Generic.HashSet[int]]::new()
            $lit=0
            for($j=9;$j -lt 49;++$j){
                for($i=10;$i -lt 92;++$i){
                    $pixel=$sample.GetPixel($i,$j)
                    if($pixel.R+$pixel.G+$pixel.B -gt 44){++$lit}
                    [void]$colors.Add($pixel.ToArgb())
                }
            }
            "VIEW $n unique=$($colors.Count) lit=$lit"
            if($colors.Count -lt 28 -or $lit -lt 9){throw "Empty in-game view $n"}
        }finally{$sample.Dispose()}
    }finally{$full.Dispose()}
}
"PRISM_INSTALL_OK $path"
