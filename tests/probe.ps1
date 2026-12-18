$ErrorActionPreference='Stop'
$s=Get-Content -Raw -Encoding utf8 (Join-Path $PSScriptRoot '../tuanjie/Assets/Scripts/PerformanceProbe.cs')
$m='namespace UnityEngine {public static class Mathf {public static float Max(float a,float b)=>System.Math.Max(a,b);public static int Max(int a,int b)=>System.Math.Max(a,b);public static float Min(float a,float b)=>System.Math.Min(a,b);public static int RoundToInt(float a)=>(int)System.Math.Round(a);public static int FloorToInt(float a)=>(int)System.Math.Floor(a);public static float Sin(float a)=>(float)System.Math.Sin(a);}}'
Add-Type -TypeDefinition ($s+[Environment]::NewLine+$m)
function Check($ok,$label){if(!$ok){throw $label};Write-Output "PASS $label"}
$p=[PerformanceProbe]::new()
foreach($d in @(0,-1,[float]::NaN,[float]::PositiveInfinity)){$p.Update($d)}
Check ($p.FrameCount -eq 0 -and $p.Duration -eq 0) 'invalid samples ignored'
for($i=0;$i -lt 20000;$i++){$p.Update(0.01)}
Check ($p.FrameCount -eq 20000 -and [math]::Abs($p.AvgFrameMs-10) -lt 0.001) 'full window'
for($i=0;$i -lt 200;$i++){$p.Update(0.03)}
Check ($p.FrameCount -eq 20000 -and [math]::Abs($p.AvgFrameMs-10.2) -lt 0.001) 'eviction and mean'
Check ([math]::Abs($p.CurrentFrameMs-30) -lt 0.001 -and $p.Low1Fps -eq 33 -and $p.Low01Fps -eq 33) 'latest and slowest frames'
$p.SeedDebugData(0)
Check ($p.FrameCount -eq 0 -and $p.AvgFrameMs -eq 0 -and $p.CurrentFrameMs -eq 0 -and !$p.IsComplete) 'seed reset'
$p.SeedDebugData(10)
Check ($p.FrameCount -eq 600 -and $p.AvgFrameMs -gt 0 -and $p.Evaluate().low1Fps -gt 0) 'debug accumulator'
