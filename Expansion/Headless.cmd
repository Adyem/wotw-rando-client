@echo off
setlocal
cd /d "%~dp0" || exit /b 1
python -B Headless.py %*
exit /b %errorlevel%
