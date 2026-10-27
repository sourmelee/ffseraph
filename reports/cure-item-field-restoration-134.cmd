@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src /I tests reports/cure-item-field-restoration-driver-134.cpp build/Release/seraph_core.lib /Fe:build/cure_item_field_restoration_134.exe /Fo:build/ /link gdiplus.lib ole32.lib > build/cure-item-field-restoration-build-134.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\cure_item_field_restoration_134.exe "..\Android\proper_obb" build\cure-item-smoke\cure-item-field-return-134.ffs build\cure-item-restored-field > build/cure-item-field-restoration-134.log 2>&1
@exit /b %errorlevel%
