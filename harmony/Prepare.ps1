#requires -Version 7.0
<#
  Make a clean copy for the OHOS build. No engine source or signing keys are copied.
  Invoke from PowerShell 7. The destination must be new and outside this repository.
#>
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference='Stop'
$repo=(Get-Item -LiteralPath (Join-Path $PSScriptRoot '..')).FullName
$source=Join-Path $repo unreal
$work=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
if((Test-Path -LiteralPath $work) -or $work.StartsWith("$repo$([IO.Path]::DirectorySeparatorChar)",[StringComparison]::OrdinalIgnoreCase)){
    throw 'Choose a new build directory outside the source tree.'
}
$game=Join-Path $work 'PastPerihelion'
New-Item -ItemType Directory -Path $game | Out-Null
foreach($part in 'Source','Config','Content'){
    $from=Join-Path $source $part
    foreach($item in Get-ChildItem -LiteralPath $from -File -Recurse){
        if($item.Extension -notin '.h','.cpp','.inc','.cs','.ini','.uasset','.meshbin','.topo','.rig','.pmesh','.ttf','.txt','.mp4'){continue}
        if($item.Extension -eq '.mp4' -and $item.Name -notmatch '^(Vigil|(Yard|Berth|Approach|Front|Strike|Land)_HD)\.mp4$'){continue}
        if($item.Extension -in '.txt','.ttf' -and $item.Directory.Name -ne 'Typography'){continue}
        if($item.Name -match '^(User|Local|Private)' -or $item.Attributes -band [IO.FileAttributes]::ReparsePoint){continue}
        $target=Join-Path $game ([IO.Path]::GetRelativePath($source,$item.FullName))
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
        Copy-Item -LiteralPath $item.FullName -Destination $target
    }
}
# The OHOS cook host plays no movies. The tablet uses the native ArkUI
# video surface, so the Win64 Electra module is not a cook dependency.
$descriptor=Get-Content -LiteralPath "$source/PastPerihelion.uproject" -Raw | ConvertFrom-Json
$descriptor.Plugins=@($descriptor.Plugins|Where-Object Name -ne 'ElectraPlayer')
$descriptor|ConvertTo-Json -Depth 24|Set-Content -LiteralPath "$game/PastPerihelion.uproject" -Encoding utf8NoBOM
$ini=Join-Path $game 'Config/DefaultEngine.ini'
$content=Get-Content -LiteralPath $ini -Raw
$content=$content -replace '(?im)^[ \t]*(SecurityToken|KeyStorePassword|KeyPassword|KeyAlias|KeyStore)\s*=.*(\r?\n)?',''
$content=$content.Replace('r.ReflectionMethod=2',"r.ReflectionMethod=0`nr.ForwardShading=True`nr.SupportSkyAtmosphereAffectsHeightFog=False").Replace('r.SSR.Quality=4','r.SSR.Quality=0')
$content+="`n[/Script/LinuxTargetPlatform.LinuxTargetSettings]`n!TargetedRHIs=ClearArray`n+TargetedRHIs=SF_VULKAN_SM5`n"
[IO.File]::WriteAllText($ini,$content)
$ini=Join-Path $game 'Config/DefaultGame.ini'
$content=(Get-Content -LiteralPath $ini -Raw).Replace('bUseIoStore=True','bUseIoStore=False')
[IO.File]::WriteAllText($ini,$content)
foreach($rel in 'Source/PastPerihelion/PastPerihelion.Build.cs','Content/Geometry/Watch.rig','Content/Geometry/Vigil.topo','Content/Movies/Vigil.mp4','Content/FirstLight/M_Watch.uasset','Content/Geometry/PrismDais.pmesh','Content/Typography/PrismDeck.ttf','Content/Prism/M_Facet.uasset'){
    if(!(Test-Path -LiteralPath "$game/$rel" -PathType Leaf)){throw "Missing $rel"}
}
Write-Output "$game/PastPerihelion.uproject"
