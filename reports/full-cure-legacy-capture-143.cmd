@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/full-cure-legacy-143-src build/full_cure_legacy_capture_143.cpp build/full-cure-baseline-142.lib /Fe:build/full_cure_legacy_capture_143.exe /Fo:build/full_cure_legacy_capture_143.obj /link gdiplus.lib ole32.lib > build/full-cure-legacy-build-143.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\full_cure_legacy_capture_143.exe "..\Android\proper_obb" reports build/full-cure-legacy-143 > build/full-cure-legacy-capture-143.log 2>&1
@set capture_result=%errorlevel%
@type build\full-cure-legacy-capture-143.log
@exit /b %capture_result%
