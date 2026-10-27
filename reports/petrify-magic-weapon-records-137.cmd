@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/petrify-legacy-137-src build/petrify_weapon_records_137.cpp build/petrify-baseline-136.lib /Fe:build/petrify_weapon_records_137.exe /Fo:build/petrify_weapon_records_137.obj /link gdiplus.lib ole32.lib > build/petrify-weapon-records-build-137.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\petrify_weapon_records_137.exe "..\Android\proper_obb" > build/petrify-weapon-records-137.log 2>&1
@exit /b %errorlevel%
