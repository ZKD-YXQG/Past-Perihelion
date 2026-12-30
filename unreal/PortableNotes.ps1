#requires -Version 7.0
# SPDX-License-Identifier: MIT
# Keep credits usable without a source checkout. Relative links to code and
# Blender scenes become repository paths. All other local links must work.
param([Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference='Stop'
$target=(Resolve-Path -LiteralPath $Destination).Path
$repo=Split-Path -Parent $PSScriptRoot
$rel=[IO.Path]::GetRelativePath($PSScriptRoot,$target).Replace('\','/')
if($rel -notmatch '^(Saved|ReleaseBuild)/[^.].+'){throw 'Choose a build directory'}
$files=[ordered]@{
    'Playtest.md'='README.md'
    'RELEASE-012.md'='RELEASE-012.md'
    '试玩说明.txt'='试玩说明.txt'
    'Controls.en.txt'='Controls.en.txt'
    'NOTICE.txt'='NOTICE.txt'
    'ART.md'='ART.md'
    'Orbit.md'='Orbit.md'
    'STORY.md'='STORY.md'
    'Audio/README.md'='Audio/README.md'
    'Audio/VSCO-manifest.json'='Audio/VSCO-manifest.json'
    'Audio/PrismSources/sources.json'='Audio/PrismSources/sources.json'
    'Audio/PrismStage/recordings.json'='Audio/PrismStage/recordings.json'
    'Art/Meridian/Samples/sources.json'='Art/Meridian/Samples/sources.json'
    'Art/Prism/Plates.json'='Art/Prism/Plates.json'
    '../LICENSES/MIT.txt'='LICENSES/MIT.txt'
    '../LICENSES/README.md'='LICENSES/README.md'
    '../LICENSE'='LICENSE'
    'Content/Typography/OFL.txt'='LICENSES/OFL.txt'
}
$lookup=@{}
foreach($name in $files.Keys){
    $lookup[(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot $name)).Path]=$files[$name]
}
$lookup[(Resolve-Path -LiteralPath "$repo/LICENSES").Path]='LICENSES/README.md'
foreach($name in $files.Keys){
    $src=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot $name)).Path
    $dest=Join-Path $target $files[$name]
    $folder=Split-Path -Parent $dest
    [void](New-Item -ItemType Directory -Force -Path $folder)
    if(!$src.EndsWith('.md')){
        Copy-Item -LiteralPath $src -Destination $dest -Force
        continue
    }
    $text=[IO.File]::ReadAllText($src)
    $link='\[([^\]\r\n]+)\]\(([^)\r\n]+)\)'
    $updated=[regex]::Replace($text,$link,[Text.RegularExpressions.MatchEvaluator]{
        param($m)
        $href=$m.Groups[2].Value
        if($href -match '^(#|https?://|mailto:)'){return $m.Value}
        $parts=$href.Split('#',2)
        $path=[IO.Path]::GetFullPath([Uri]::UnescapeDataString($parts[0]),(Split-Path -Parent $src)).TrimEnd('\','/')
        $title=$m.Groups[1].Value
        if($lookup.ContainsKey($path)){
            $to=[IO.Path]::GetRelativePath($folder,(Join-Path $target $lookup[$path])).Replace('\','/')
            if($parts.Count -gt 1){$to+='#'+$parts[1]}
            return '['+$title+']('+$to+')'
        }
        $where=[IO.Path]::GetRelativePath($repo,$path).Replace('\','/')
        if($where.StartsWith('..') -or !(Test-Path -LiteralPath $path)){throw "Unresolved note in $name ($href)"}
        return $title+' (`'+$where+'`)'
    })
    [IO.File]::WriteAllText($dest,$updated)
}
