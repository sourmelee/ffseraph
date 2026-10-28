@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/formula-legacy-140-src build/formula_records_140.cpp build/formula-baseline-139.lib /Fe:build/formula_records_140.exe /Fo:build/formula_records_140.obj /link gdiplus.lib ole32.lib > build/formula-records-build-140.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\formula_records_140.exe "..\Android\proper_obb" > build/formula-records-140.log 2>&1
@exit /b %errorlevel%
