param([string]$Blender='F:/blender/blender.exe')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
foreach($asset in 'Skiff','Survivor'){
    & $Blender -b --factory-startup -t 4 --python-exit-code 1 -P "Art/$asset.py"
    if($LASTEXITCODE){throw "Export failed for $asset"}
}
