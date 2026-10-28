@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src build/support_order_probe_142.cpp build/Release/seraph_core.lib /Fe:build/support_order_probe_142.exe /Fo:build/support_order_probe_142.obj /link gdiplus.lib ole32.lib > build/support-order-build-142.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\support_order_probe_142.exe build/support-order-probe-142.txt > build/support-order-probe-final-142.log 2>&1
@set probe_result=%errorlevel%
@type build\support-order-probe-final-142.log
@exit /b %probe_result%
