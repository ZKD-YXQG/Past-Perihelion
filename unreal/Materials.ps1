param([string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./Compile.ps1 -Engine $Engine
$backup = Join-Path $pwd ("Saved/MaterialSources/" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $backup -Force | Out-Null
$source = Join-Path $pwd 'Content/FirstLight'
$names='M_RiftHull','M_RiftIce','M_RiftSnow','M_RiftFX','M_RiftSky','M_Watch'
foreach ($name in $names) {
    $asset = Join-Path $source ($name+'.uasset')
    if(Test-Path -LiteralPath $asset) {
        Move-Item -LiteralPath $asset -Destination $backup
    }
}
try {
$ue="$Engine/Engine"
& "$ue/Binaries/Win64/UnrealEditor-Cmd.exe" "$pwd/PastPerihelion.uproject" -RiftAuthor -run=pythonscript "-script=$pwd/Art/RiftMaterials.py" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" -unattended -nop4 -nosound -RenderOffscreen "-abslog=$pwd/riftmaterials.log"
if($LASTEXITCODE){throw 'Import failed'}
foreach($name in $names){
    if(!(Test-Path -LiteralPath (Join-Path $source ($name+'.uasset')))){throw "Missing $name"}
}
} catch {
    Get-ChildItem -LiteralPath $backup -Filter '*.uasset' | ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $source -Force }
    throw
}
