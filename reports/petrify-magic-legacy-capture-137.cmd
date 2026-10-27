@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/petrify-legacy-137-src /I src /I tests build/petrify_legacy_capture_137.cpp build/petrify-baseline-136.lib /Fe:build/petrify_legacy_capture_137.exe /Fo:build/petrify_legacy_capture_137.obj /link gdiplus.lib ole32.lib > build/petrify-legacy-build-137.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\petrify_legacy_capture_137.exe "..\Android\proper_obb" reports build\petrify-legacy-137 > build/petrify-legacy-capture-137.log 2>&1
@exit /b %errorlevel%
