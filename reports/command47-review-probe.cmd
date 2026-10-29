@call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
@cl /nologo /std:c++17 /EHsc /O2 /MD /I src tools/command47_review_probe.cpp build/Release/seraph_core.lib /Fe:build/command47_review_probe.exe /Fo:build/command47_review_probe.obj /link gdiplus.lib ole32.lib > build/command47-review-probe-build.log 2>&1
@if errorlevel 1 exit /b %errorlevel%
@build\command47_review_probe.exe "..\Android\proper_obb" reports/dragoon-jump-menu-148.ffs build/command47-review-probe.json > build/command47-review-probe.log 2>&1
@set review_result=%errorlevel%
@type build\command47-review-probe.log
@exit /b %review_result%
