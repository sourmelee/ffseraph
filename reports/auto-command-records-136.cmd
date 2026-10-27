@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/auto-command-legacy-136-src build/auto_command_records_136.cpp build/auto-command-baseline-135.lib /Fe:build/auto_command_records_136.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/auto-command-records-build-136.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\auto_command_records_136.exe "..\Android\proper_obb" > build/auto-command-records-136.log 2>&1
@exit /b %errorlevel%
