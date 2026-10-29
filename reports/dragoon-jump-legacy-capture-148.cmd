@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/dragoon-legacy-148-src reports/dragoon-jump-legacy-capture-148.cpp build/dragoon-legacy-148-src/story_save.cpp build/dragoon-legacy-148-src/debug_profile.cpp build/dragoon-baseline-dcd8d68.lib /Fe:build/dragoon_capture_148.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/dragoon-legacy-build-148.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\dragoon_capture_148.exe "..\Android\proper_obb" reports build/dragoon-original-148 > build/dragoon-legacy-capture-148.log 2>&1
@set capture_result=%errorlevel%
@type build\dragoon-legacy-capture-148.log
@exit /b %capture_result%
