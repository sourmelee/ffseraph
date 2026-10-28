@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/drain-legacy-139-src build/drain_legacy_capture_139.cpp build/drain-baseline-138.lib /Fe:build/drain_legacy_capture_139.exe /Fo:build/drain_legacy_capture_139.obj /link gdiplus.lib ole32.lib > build/drain-legacy-build-139.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\drain_legacy_capture_139.exe "..\Android\proper_obb" reports build/drain-legacy-139 > build/drain-legacy-capture-139.log 2>&1
@exit /b %errorlevel%
