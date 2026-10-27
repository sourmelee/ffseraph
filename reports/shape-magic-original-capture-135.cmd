@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/shape-magic-legacy-135-src /I src /I tests build/shape_magic_legacy_capture_135.cpp build/shape-magic-baseline-134.lib /Fe:build/shape_magic_legacy_capture_135.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/shape-magic-legacy-build-135.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\shape_magic_legacy_capture_135.exe "..\Android\proper_obb" reports build\shape-magic-legacy-135 > build/shape-magic-legacy-capture-135.log 2>&1
@exit /b %errorlevel%
