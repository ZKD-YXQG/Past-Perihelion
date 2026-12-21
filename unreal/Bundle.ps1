$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$dir='ReleaseBuild/0.0.4/Win64'
$name='PastPerihelion-0.0.4-Win64.zip'
if(!(Test-Path "$dir/PastPerihelion.exe")){throw "Package Win64 first"}
Copy-Item '试玩说明.txt',ART.md,Orbit.md,NOTICE.txt $dir -Force
New-Item -ItemType Directory -Force "$dir/LICENSES" | Out-Null
Copy-Item ../LICENSES/* "$dir/LICENSES" -Force
$skip=@(Get-Content "$dir/Manifest_DebugFiles_Win64.txt"|ForEach-Object {($_ -split "`t")[0]})
$base=(Resolve-Path $dir).Path
$temp=Join-Path $pwd ("Saved/"+[guid]::NewGuid().ToString()+".zip")
$zip=[IO.Compression.ZipFile]::Open($temp,'Create')
try{
    Get-ChildItem $base -Recurse -File|ForEach-Object {
        $rel=[IO.Path]::GetRelativePath($base,$_.FullName).Replace('\','/')
        if($rel -notin $skip -and $rel -notmatch '(^Manifest_|/Saved/|\.pdb$|\.log$)'){
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,$_.FullName,$rel,[IO.Compression.CompressionLevel]::Fastest)
        }
    }
}finally{$zip.Dispose()}
[IO.File]::Move($temp,(Join-Path $pwd $name),$true)
$hash=(Get-FileHash $name).Hash
"$hash  $name"|Set-Content "$name.sha256" -Encoding ascii
Get-Item $name|Select-Object Name,Length
