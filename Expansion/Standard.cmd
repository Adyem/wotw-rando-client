@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0Play.ps1" -StandardOnly
if errorlevel 1 pause
