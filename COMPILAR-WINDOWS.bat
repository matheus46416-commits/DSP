@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0portable-build.ps1"
pause
