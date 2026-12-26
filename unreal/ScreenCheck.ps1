param([ValidateSet('FilmCheck','WatchLens','VigilRecord')][string]$Mode='FilmCheck',[int]$Route=3,[switch]$Quick,[switch]$English,[switch]$Compact,[switch]$CodecCheck,[string]$Engine='H:/Unreal/UE_5.8')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./Compile.ps1 -Engine $Engine
$arg=@("$pwd/PastPerihelion.uproject",'-game',("-"+$Mode),"-WalkRoute=$Route",'-RenderOffscreen','-NoSplash','-unattended','-AudioMixer','-NoP4','-ForceRes','-ResX=1920','-ResY=1080','-windowed','-ExecCmds=t.MaxFPS 60',"-abslog=$pwd/$Mode.log")
if($English){$arg+='-PPEnglish'}else{$arg+='-PPChinese'}
if($Compact){$arg+='-PPCompact'}
if($CodecCheck){$arg+='-PPCodecCheck'}
if($Quick){$arg+='-SkipFilm'}
& "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @arg|Out-Null
if($LASTEXITCODE -or !(Select-String -Path "$Mode.log" -Pattern $(if($Mode -eq 'FilmCheck'){'FILM_CHECK_END'}elseif($Mode -eq 'VigilRecord'){'VIGIL_RECORD_PASS reloads=6'}else{'WATCH_LENS_PASS'}) -Quiet)){throw "$Mode failed"}
if($Mode -eq 'FilmCheck' -and !(Select-String -Path "$Mode.log" -Pattern $(if($Quick){'FILM_CHECK_END frames=1 resumed=1 awake=1'}else{'FILM_CHECK_END frames=19 resumed=1 awake=1'}) -Quiet)){throw 'Playback validation failed'}
Write-Output "$Mode verified"
