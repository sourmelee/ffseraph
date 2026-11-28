@echo off
setlocal
if not defined FFSERAPH_LAUNCHER_PYTHON if exist "%~dp0build\CMakeCache.txt" (
  for /f "tokens=1,* delims==" %%A in ('findstr /B /C:"Python3_EXECUTABLE:" /C:"_Python3_EXECUTABLE:" "%~dp0build\CMakeCache.txt"') do (
    if exist "%%B" set "FFSERAPH_LAUNCHER_PYTHON=%%B"
  )
)
if defined FFSERAPH_LAUNCHER_PYTHON goto configured
py -3 --version >nul 2>nul
if not errorlevel 1 goto pylauncher
python "%~dp0launcher\ffseraph_launcher.py" %*
goto done

:configured
"%FFSERAPH_LAUNCHER_PYTHON%" "%~dp0launcher\ffseraph_launcher.py" %*
goto done

:pylauncher
py -3 "%~dp0launcher\ffseraph_launcher.py" %*

:done
set "seraphExit=%errorlevel%"
if not "%seraphExit%"=="0" if "%~1"=="" pause
exit /b %seraphExit%
