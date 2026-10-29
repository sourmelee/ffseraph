@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/scripted-strikes-legacy-146-src build/scripted_strikes_legacy_capture_146.cpp build/scripted-strikes-baseline-145.lib /Fe:build/scripted_strikes_legacy_capture_146.exe /Fo:build/scripted_strikes_legacy_capture_146.obj /link gdiplus.lib ole32.lib > build/scripted-strikes-legacy-build-146.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\scripted_strikes_legacy_capture_146.exe "..\Android\proper_obb" reports build/scripted-strikes-legacy-146 > build/scripted-strikes-legacy-capture-146.log 2>&1
@set capture_result=%errorlevel%
@type build\scripted-strikes-legacy-capture-146.log
@exit /b %capture_result%
