@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/utility-legacy-138-src build/utility_records_138.cpp build/utility-baseline-137.lib /Fe:build/utility_records_138.exe /Fo:build/utility_records_138.obj /link gdiplus.lib ole32.lib > build/utility-records-build-138.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\utility_records_138.exe "..\Android\proper_obb" > build/utility-records-138.log 2>&1
@exit /b %errorlevel%
