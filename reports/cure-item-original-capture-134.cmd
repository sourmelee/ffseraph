@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src /I tests build/cure_item_legacy_capture_134.cpp build/cure-item-baseline-133.lib /Fe:build/cure_item_legacy_capture_134.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/cure-item-legacy-build-134.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\cure_item_legacy_capture_134.exe "..\Android\proper_obb" reports build\cure-item-legacy-134 > build/cure-item-legacy-capture-134.log 2>&1
@exit /b %errorlevel%
