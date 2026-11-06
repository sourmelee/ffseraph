@echo off
setlocal
set "walkExe=%~dp0build\mc17-walk\Release\ffseraph_walk.exe"
set "previewAssets=%~dp0..\Android\proper_obb_mc17_preview"
if not exist "%walkExe%" (
  echo The isolated MC17 walking preview build is missing.
  echo See reports\mc17_runtime_2026-11-06\README.md in the workspace.
  pause
  exit /b 1
)

echo FFSeraph MC17 stair preview
echo 1. Map 606, upper stairs
echo 2. Map 2416, lower stairs and landing
choice /c 12Q /n /m "Choose a map [1, 2, Q to quit]: "
set "selected=%errorlevel%"
if "%selected%"=="3" exit /b 0
if not "%selected%"=="1" if not "%selected%"=="2" exit /b 1
set "mapKey=0:1:606"
set "spawn=3,6"
if "%selected%"=="2" (
  set "mapKey=11:5:2416"
  set "spawn=1,12"
)

echo.
echo C. MC17 stair candidate
echo P. Current FFOracle Mobile port
echo A. Android original
choice /c CPAQ /n /m "Choose a tileset [C, P, A, Q to quit]: "
set "selected=%errorlevel%"
if "%selected%"=="4" exit /b 0
if not "%selected%"=="1" if not "%selected%"=="2" if not "%selected%"=="3" exit /b 1
set "assetVariant=MC17 stair candidate"
if "%selected%"=="2" set "assetVariant=FFOracle Mobile port"
if "%selected%"=="3" set "assetVariant=Android"
if not exist "%previewAssets%\%assetVariant%\mc17_0.dat" (
  echo The selected preview assets are missing.
  echo See reports\mc17_runtime_2026-11-06\README.md in the workspace.
  pause
  exit /b 1
)

"%walkExe%" "%previewAssets%\%assetVariant%" --map "%mapKey%" --spawn "%spawn%"
set "seraphExit=%errorlevel%"
if not "%seraphExit%"=="0" pause
exit /b %seraphExit%
