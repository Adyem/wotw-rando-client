@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0Review.ps1" %*
pause