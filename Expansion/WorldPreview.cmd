@echo off
setlocal
cd /d "%~dp0"
echo This preview uses fresh copies. Changes stay in this preview only.
powershell.exe -NoProfile -File "%~dp0WorldPreview.ps1" %*
if errorlevel 1 pause
