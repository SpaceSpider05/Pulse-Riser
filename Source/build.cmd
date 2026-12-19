@echo off
setlocal
pushd "%~dp0"
if not defined ZIG set "ZIG=zig"
if not defined MAKENSIS set "MAKENSIS=makensis"
set "libs=-luser32 -lgdi32 -lole32 -lshell32 -luuid -lcomdlg32"
if not exist ..\Windows mkdir ..\Windows
if not exist ..\build mkdir ..\build
"%ZIG%" cc riser.c -DV3 -O2 -shared -s %libs% -o ..\build\PulseRiser.vst3.dll || goto fail
copy /y ..\build\PulseRiser.vst3.dll ..\build\PulseRiser.vst3 >nul || goto fail
"%ZIG%" cc riser.c -O2 -shared -s %libs% -o ..\build\PulseRiser.dll || goto fail
"%ZIG%" cc effects.c -DVERB -O2 -shared -s %libs% -o ..\build\BloomReverb.dll || goto fail
"%ZIG%" cc effects.c -O2 -shared -s %libs% -o ..\build\SliceStutter.dll || goto fail
for %%a in (engine_test qa host_test) do (
 "%ZIG%" cc %%a.c -O2 -UNDEBUG %libs% -o ..\build\%%a.exe || goto fail
 pushd ..\build
 %%a.exe || (popd & goto fail)
 popd
)
for %%a in (PulseRiser.vst3 PulseRiser.dll SliceStutter.dll BloomReverb.dll) do copy /y ..\build\%%a ..\Windows\ >nul || goto fail
copy /y VST3-LICENSE ..\Windows\ >nul || goto fail
if /i "%~1"=="installer" "%MAKENSIS%" /V2 Riser.nsi || goto fail
popd
exit /b 0
:fail
popd
exit /b 1
