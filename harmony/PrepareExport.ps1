#requires -Version 7.0
# Build on a local, licensed OHUnrealEngine export. Never add its template to Git.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Export,
    [Parameter(Mandatory)][string]$Destination,
    [Parameter(Mandatory)][string]$DevEco,
    [Parameter(Mandatory)][string]$Project,
    [Parameter(Mandatory)][string]$Cooked,
    [Parameter(Mandatory)][string]$PakFiles,
    [string]$Stage,
    [string]$Film,
    [string]$BundleName='com.pastperihelion.firstlight',
    [string]$Python = 'python'
)
$ErrorActionPreference='Stop'
$inputDir=(Resolve-Path -LiteralPath $Export).Path
$root=Split-Path -Parent (Resolve-Path -LiteralPath $Project).Path
$work=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
$repo=(Resolve-Path "$PSScriptRoot/..").Path
if(Test-Path -LiteralPath $work){throw 'Use an empty destination that does not yet exist'}
foreach($item in @($inputDir,$repo,$root)){
    if($work.StartsWith("$item\",[StringComparison]::OrdinalIgnoreCase)){throw 'Use an independent directory'}
}
if(!$Stage){$Stage="$inputDir/entry/src/main/resources/rawfile/uefiles"}
if(!$Film){$Film="$root/Content/Movies/Vigil.mp4"}
foreach($file in @("$Stage/MANIFEST.txt","$inputDir/entry/src/main/cpp/napi_init.cpp","$root/Source/PPAudioOHOS/PPAudioOHOS.Build.cs",
    "$DevEco/tools/node/node.exe","$Cooked/Engine/Content/EngineFonts/RobotoDistanceField.uasset",$Film)){
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing $file"}
}
if((Test-Path -LiteralPath "$inputDir/local.properties") -or
    (Select-String -LiteralPath "$inputDir/build-profile.json5" -Pattern 'storePassword|keyPassword|certpath' -Quiet)){
    throw 'Choose the unmodified Stage export, without signing settings'
}
New-Item -ItemType Directory -Path $work|Out-Null
# Keep only the app template. Neither development libraries nor stale stage data are copied.
& robocopy.exe $inputDir $work /E /XJ /MT:3 /NFL /NDL /NJH /NJS /NP /R:1 /W:1 /XD .hvigor .idea .cxx build oh_modules scripts uefiles libs /XF local.properties oh-package-lock.json5 *.p7b *.p12 *.cer *.jks *.pem *.keystore *.key *.pfx *.so *.hap *.app *.log |Out-Null
if($LASTEXITCODE -gt 7){throw 'Copying template failed'}
$node="$DevEco/tools/node/node.exe"
& $node "$PSScriptRoot/ConfigureExport.cjs" $work $DevEco $BundleName
if($LASTEXITCODE){throw 'ConfigureExport failed'}
& $Python "$PSScriptRoot/IntegrateShell.py" $work --bundle $BundleName
if($LASTEXITCODE){throw 'IntegrateShell failed'}
& $Python "$PSScriptRoot/PackCabin.py" --stage $Stage --pak-files $PakFiles --cooked $Cooked --geometry "$root/Content/Geometry" --film $Film --out "$work/entry/src/main/resources/rawfile/uefiles"
if($LASTEXITCODE){throw 'PackCabin failed'}
Write-Output 'OHOS_EXPORT_READY'
