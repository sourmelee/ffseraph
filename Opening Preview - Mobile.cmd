@echo off
setlocal
if not exist "%~dp0build\Release\ffseraph_narration.exe" (
  echo Build FFSeraph first by running build.ps1 -Retail in PowerShell.
  pause
  exit /b 1
)
if not exist "%~dp0..\Android\proper_obb_mobile\boot_data.dat" (
  echo The original game assets are missing from Android\proper_obb_mobile.
  pause
  exit /b 1
)
"%~dp0build\Release\ffseraph_narration.exe" "%~dp0..\Android\proper_obb_mobile" %*
set "seraphExit=%errorlevel%"
if not "%seraphExit%"=="0" pause
exit /b %seraphExit%
