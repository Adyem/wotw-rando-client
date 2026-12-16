@echo off
call "%~dp0Headless.cmd" --watch
exit /b %errorlevel%
