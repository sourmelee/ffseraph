@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src /I tests build/revival_magic_legacy_capture_132.cpp build/revival-magic-baseline-131.lib /Fe:build/revival_magic_legacy_capture_132.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/revival-magic-legacy-build-132.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\revival_magic_legacy_capture_132.exe "..\Android\proper_obb" reports build\revival-magic-legacy-132 > build/revival-magic-legacy-capture-132.log 2>&1
@exit /b %errorlevel%
