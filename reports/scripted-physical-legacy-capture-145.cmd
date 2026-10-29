@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/scripted-physical-legacy-145-src build/scripted_physical_legacy_capture_145.cpp build/scripted-physical-baseline-144.lib /Fe:build/scripted_physical_legacy_capture_145.exe /Fo:build/scripted_physical_legacy_capture_145.obj /link gdiplus.lib ole32.lib > build/scripted-physical-legacy-build-145.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\scripted_physical_legacy_capture_145.exe "..\Android\proper_obb" reports build/scripted-physical-legacy-verified-145 > build/scripted-physical-legacy-capture-145.log 2>&1
@set capture_result=%errorlevel%
@type build\scripted-physical-legacy-capture-145.log
@exit /b %capture_result%
