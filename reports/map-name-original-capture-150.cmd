@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I build/map-name-original-149-src build/map_name_capture.cpp build/map-name-baseline-149.lib /Fe:build/map_name_capture.exe /Fo:build/map_name_capture.obj /link gdiplus.lib ole32.lib > build/map-name-capture-build-150.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\map_name_capture.exe "..\Android\proper_obb" build/Release/saves/slot-3.ffs build/map-name-original-150 > build/map-name-capture-150.log 2>&1
@set capture_result=%errorlevel%
@type build\map-name-capture-150.log
@exit /b %capture_result%
