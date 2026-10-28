@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/blue-legacy-141-src build/blue_legacy_capture_141.cpp build/blue-baseline-140.lib /Fe:build/blue_legacy_capture_141.exe /Fo:build/blue_legacy_capture_141.obj /link gdiplus.lib ole32.lib > build/blue-legacy-build-141.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\blue_legacy_capture_141.exe "..\Android\proper_obb" reports build/blue-legacy-141 > build/blue-legacy-capture-141.log 2>&1
@exit /b %errorlevel%
