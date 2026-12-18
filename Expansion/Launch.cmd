@echo off
setlocal
cd /d "%~dp0"
if exist "%~dp0Genesis.package.json" (
    powershell.exe -NoProfile -File "%~dp0Play.ps1" -CampaignLauncher
) else (
    powershell.exe -NoProfile -File "%~dp0SteamEntry.ps1" -LaunchGenesis
)
if errorlevel 1 pause
