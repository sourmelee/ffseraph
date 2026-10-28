@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/support-legacy-142-src build/support_legacy_capture_142.cpp build/support-baseline-141.lib /Fe:build/support_legacy_capture_142.exe /Fo:build/support_legacy_capture_142.obj /link gdiplus.lib ole32.lib > build/support-legacy-build-142.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\support_legacy_capture_142.exe "..\Android\proper_obb" reports build/support-legacy-142 > build/support-legacy-capture-142.log 2>&1
@exit /b %errorlevel%
