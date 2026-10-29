@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/memorandom-legacy-149-src reports/memorandom-legacy-capture-149.cpp build/memorandom-legacy-149-src/story_save.cpp build/memorandom-legacy-149-src/debug_profile.cpp build/memorandom-baseline-148.lib /Fe:build/memorandom_capture_149.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/memorandom-legacy-build-149.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\memorandom_capture_149.exe "..\Android\proper_obb" reports build/memorandom-original-149 > build/memorandom-legacy-capture-149.log 2>&1
@set capture_result=%errorlevel%
@type build\memorandom-legacy-capture-149.log
@exit /b %capture_result%
