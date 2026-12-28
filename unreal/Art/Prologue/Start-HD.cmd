@echo off
setlocal
cd /d "%~dp0"
start "" "%~dp0PastPerihelion.exe" -PPCompact -UserDir="%LOCALAPPDATA%\PastPerihelion-Systems-HD/"
endlocal
