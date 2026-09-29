@echo off
if not exist "%~dp0build\Release\ffseraph_walk.exe" (
  echo Build FFSeraph first by running build.ps1 -Retail in PowerShell.
  pause
  exit /b 1
)
"%~dp0build\Release\ffseraph_walk.exe" "%~dp0..\Android\proper_obb" --npc on
if errorlevel 1 pause
