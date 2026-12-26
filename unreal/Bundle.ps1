param([switch]$HD)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$dir='ReleaseBuild/0.0.7/Win64'
$name=if($HD){'PastPerihelion-0.0.7-Win64-HD.zip'}else{'PastPerihelion-0.0.7-Win64.zip'}
if(!(Test-Path "$dir/PastPerihelion.exe")){throw "Package Win64 first"}
Copy-Item '试玩说明.txt','Controls.en.txt',ART.md,Orbit.md,NOTICE.txt,'RELEASE-007.md' $dir -Force
Copy-Item -LiteralPath "STORY.md" -Destination $dir -Force
New-Item -ItemType Directory -Force "$dir/LICENSES" | Out-Null
Copy-Item ../LICENSES/* "$dir/LICENSES" -Force
Copy-Item -LiteralPath 'Content/Typography/OFL.txt' -Destination "$dir/LICENSES/OFL.txt" -Force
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
