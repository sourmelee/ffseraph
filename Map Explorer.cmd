@echo off
setlocal
powershell.exe -NoProfile -STA -File "%~dp0tools\map_explorer.ps1" %*
if errorlevel 1 pause
