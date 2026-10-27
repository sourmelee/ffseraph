@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src tools/petrify_icon_probe.cpp build/Release/seraph_core.lib /Fe:build/petrify_icon_probe_137.exe /Fo:build/petrify_icon_probe_137.obj /link gdiplus.lib ole32.lib > build/petrify-icon-build-137.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\petrify_icon_probe_137.exe "..\Android\proper_obb" reports\petrify-icon-probe-137.json > build/petrify-icon-probe-137.log 2>&1
@exit /b %errorlevel%
