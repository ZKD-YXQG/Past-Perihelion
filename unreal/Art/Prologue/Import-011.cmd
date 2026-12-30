@echo off
setlocal
echo Close Past Perihelion before importing.
echo Only vacant slots in the separate Zenith profile can receive copies.
choice /C YN /N /M "Copy your 0.1.1 saves? [Y/N] "
if not "%errorlevel%"=="1" exit /b
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -File "%~dp0Import-011.ps1"
if errorlevel 1 echo No more files will be copied. Check the playtest guide.
pause
endlocal
