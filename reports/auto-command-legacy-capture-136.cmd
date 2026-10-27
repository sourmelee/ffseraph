@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/auto-command-legacy-136-src /I src /I tests build/auto_command_legacy_capture_136.cpp build/auto-command-baseline-135.lib /Fe:build/auto_command_legacy_capture_136.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/auto-command-legacy-build-136.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\auto_command_legacy_capture_136.exe "..\Android\proper_obb" reports build\auto-command-legacy-136 > build/auto-command-legacy-capture-136.log 2>&1
@exit /b %errorlevel%
