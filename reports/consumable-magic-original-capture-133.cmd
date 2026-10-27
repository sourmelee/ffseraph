@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src /I tests build/consumable_magic_legacy_capture_133.cpp build/consumable-magic-baseline-132.lib /Fe:build/consumable_magic_legacy_capture_133.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/consumable-magic-legacy-build-133.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\consumable_magic_legacy_capture_133.exe "..\Android\proper_obb" reports build\consumable-magic-legacy-133 > build/consumable-magic-legacy-capture-133.log 2>&1
@exit /b %errorlevel%
