@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src build/blue_names_141.cpp build/Release/seraph_core.lib /Fe:build/blue_names_141.exe /Fo:build/blue_names_141.obj /link gdiplus.lib ole32.lib > build/blue-names-build-141.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\blue_names_141.exe "..\Android\proper_obb" > build/blue-names-141.log 2>&1
@type build\blue-names-141.log
@exit /b %errorlevel%
