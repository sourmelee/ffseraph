@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src tools/auto_icon_probe.cpp build/Release/seraph_core.lib /Fe:build/auto_icon_probe_136.exe /Fo:build/auto_icon_probe_136.obj /link gdiplus.lib ole32.lib > build/auto-command-icon-build-136.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\auto_icon_probe_136.exe "..\Android\proper_obb" reports\auto-command-icon-probe-136.json > build/auto-command-icon-probe-136.log 2>&1
@exit /b %errorlevel%
