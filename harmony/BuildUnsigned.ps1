#requires -Version 7.0
# Run in a fresh PowerShell session. This workspace never loads a signing profile.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Workspace,
    [Parameter(Mandatory)][string]$DevEco,
    [Parameter(Mandatory)][string]$Runtime,
    [Parameter(Mandatory)][string]$Film,
    [string]$BundleName='com.pastperihelion.firstlight',
    [string]$Python='python'
)
$ErrorActionPreference='Stop'
$work=(Resolve-Path -LiteralPath $Workspace).Path
$lib=Get-Item -LiteralPath $Runtime
$master=(Resolve-Path -LiteralPath $Film).Path
$tools=Join-Path $DevEco 'tools'
$node=Join-Path $tools 'node/node.exe'
$profile=Get-Content -LiteralPath "$work/build-profile.json5" -Raw|ConvertFrom-Json -AsHashtable
if($profile.app.signingConfigs.Count -or $profile.app.products[0].signingConfig -or (Test-Path "$work/local.properties")){
    throw 'A public unsigned build requires a clean export'
}
if($lib.Name -notmatch '^libPastPerihelion(-OHOS-Shipping)?\.so$'){throw 'Select the OHOS game library'}
$abi="$work/entry/libs/arm64-v8a"
[void][IO.Directory]::CreateDirectory($abi)
if(@(Get-ChildItem -LiteralPath $abi -Filter '*.so'|Where-Object Name -ne $lib.Name).Count){
    throw 'Use a clean directory for a different runtime'
}
# Preserve the linker SONAME. Renaming a Shipping library breaks the loader.
Copy-Item -LiteralPath $lib.FullName -Destination $abi -Force
$env:DEVECO_STUDIO_HOME=$DevEco
$env:DEVECO_SDK_HOME="$DevEco/sdk"
$env:JAVA_HOME="$DevEco/jbr"
$env:Path="$tools/node;$tools/ohpm/bin;$DevEco/jbr/bin;$env:Path"
$hap="$work/entry/build/default/outputs/default/entry-default-unsigned.hap"
Push-Location $work
try {
    & $node "$tools/ohpm/bin/pm-cli.js" install
    if($LASTEXITCODE){throw 'ohpm failed'}
    & $node "$tools/hvigor/hvigor/bin/hvigor.js" --mode module -p module=entry@default -p product=default -p buildMode=release assembleHap --no-daemon
    if($LASTEXITCODE -or !(Test-Path $hap)){throw 'HAP assembly failed'}
    & $Python "$PSScriptRoot/AuditTablet.py" $hap --public --film $master --bundle $BundleName
    if($LASTEXITCODE){throw 'Package validation failed'}
    Write-Output $hap
}finally{
    Pop-Location
}
