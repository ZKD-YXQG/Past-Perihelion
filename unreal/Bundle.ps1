param([switch]$HD,[switch]$Study)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$dir=if($Study){'ReleaseBuild/0.1.2-Systems/Win64'}else{'ReleaseBuild/0.1.2/Win64'}
$name=if($Study){'Asteria-Systems-Win64.zip'}elseif($HD){'PastPerihelion-0.1.2-Win64-HD.zip'}else{'PastPerihelion-0.1.2-Win64.zip'}
if($Study -or $HD){
    $HD=$true
    if(!(Test-Path "$dir/PastPerihelion.exe")){throw 'First run Package.ps1 -Platform Win64 with the matching HD settings'}
    Copy-Item -LiteralPath 'Art/Prologue/Start-HD.cmd','Art/Prologue/Import-010.cmd','Art/Prologue/Import-010.ps1','Art/Prologue/Import-011.cmd','Art/Prologue/Import-011.ps1','Art/Prologue/SHIPYARD.txt' -Destination $dir -Force
}
if(!(Test-Path "$dir/PastPerihelion.exe")){throw "Package Win64 first"}
& "$PSScriptRoot/PortableNotes.ps1" -Destination $dir
Get-ChildItem -LiteralPath 'Audio/PrismSources' -Recurse -Filter 'License.txt' -File|ForEach-Object {
    Copy-Item -LiteralPath $_.FullName -Destination "$dir/LICENSES/kenney-$($_.Directory.Name).txt" -Force
}
$films=Join-Path $dir 'PastPerihelion/Content/Movies'
$expected=@('Yard','Berth','Approach','Front','Strike','Land')
$required=@('Vigil.mp4')+@($expected|ForEach-Object {$_+'_HD.mp4'})
if(!$HD -and (Get-ChildItem -LiteralPath $films -Filter '*_4K.mp4' -File)){
    $required+=@($expected|ForEach-Object {$_+'_4K.mp4'})
}
foreach($movie in $required){
    if(!(Test-Path -LiteralPath "$films/$movie" -PathType Leaf)){throw "Missing $movie"}
}
$skip=@(Get-Content "$dir/Manifest_DebugFiles_Win64.txt"|ForEach-Object {($_ -split "`t")[0]})
$base=(Resolve-Path $dir).Path
$temp=Join-Path $pwd ("Saved/"+[guid]::NewGuid().ToString()+".zip")
$zip=[IO.Compression.ZipFile]::Open($temp,'Create')
try{
    Get-ChildItem $base -Recurse -File|ForEach-Object {
        $rel=[IO.Path]::GetRelativePath($base,$_.FullName).Replace('\','/')
        if(!$HD -and $rel -in 'Start-HD.cmd','Import-010.cmd','Import-010.ps1','Import-011.cmd','Import-011.ps1','SHIPYARD.txt'){return}
        if($_.Extension -eq '.mp4' -and $_.Name -notin $required){return}
        if($rel -match '(?i)(\.keystore|\.pfx|\.p12|\.p7b|\.key|\.cer|\.pem|\.jks|\.dmp|\.bak|\.sav|\.env|local\.properties)$'){
            throw "Unexpected file $rel"
        }
        if($rel -notin $skip -and $rel -notmatch '(^Manifest_|(^|/)Saved/|\.pdb$|\.log$)'){
            $mode=if($_.Extension -in '.mp4','.ucas','.pak'){[IO.Compression.CompressionLevel]::NoCompression}else{[IO.Compression.CompressionLevel]::Fastest}
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$_.FullName,$rel,$mode)
        }
    }
}finally{$zip.Dispose()}
$read=[IO.Compression.ZipFile]::OpenRead($temp)
try{
    $list=$read.Entries.FullName
    if($HD -and ('Start-HD.cmd' -notin $list -or 'SHIPYARD.txt' -notin $list)){throw 'Missing preview launcher'}
    foreach($movie in $required){
        if("PastPerihelion/Content/Movies/$movie" -notin $list){throw "Movie not archived $movie"}
    }
    if(@($list|Where-Object {$_ -like '*.mp4'}).Count -ne $required.Count){throw 'Unexpected movie in archive'}
    if('PastPerihelion.exe' -notin $list -or 'LICENSES/MIT.txt' -notin $list -or 'NOTICE.txt' -notin $list){
        throw 'Missing launcher or notices'
    }
}finally{$read.Dispose()}
[IO.File]::Move($temp,(Join-Path $pwd $name),$true)
$hash=(Get-FileHash $name).Hash
"$hash  $name"|Set-Content "$name.sha256" -Encoding ascii
Get-Item $name|Select-Object Name,Length
