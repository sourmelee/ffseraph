@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/boost-jump-legacy-147-src build/boost_jump_legacy_capture_147.cpp build/boost-jump-baseline-146.lib /Fe:build/boost_jump_legacy_capture_147.exe /Fo:build/boost_jump_legacy_capture_147.obj /link gdiplus.lib ole32.lib > build/boost-jump-legacy-build-147.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\boost_jump_legacy_capture_147.exe "..\Android\proper_obb" reports build/boost-jump-legacy-147 > build/boost-jump-legacy-capture-147.log 2>&1
@set capture_result=%errorlevel%
@type build\boost-jump-legacy-capture-147.log
@exit /b %capture_result%
