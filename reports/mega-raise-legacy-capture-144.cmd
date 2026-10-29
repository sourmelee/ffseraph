@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/mega-raise-legacy-144-src build/mega_raise_legacy_capture_144.cpp build/mega-raise-baseline-143.lib /Fe:build/mega_raise_legacy_capture_144.exe /Fo:build/mega_raise_legacy_capture_144.obj /link gdiplus.lib ole32.lib > build/mega-raise-legacy-build-144.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\mega_raise_legacy_capture_144.exe "..\Android\proper_obb" reports build/mega-raise-legacy-144 > build/mega-raise-legacy-capture-144.log 2>&1
@set capture_result=%errorlevel%
@type build\mega-raise-legacy-capture-144.log
@exit /b %capture_result%
