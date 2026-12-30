@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Usage: build.cmd [path-to-sdk] [-Debug or -Release] [-TraceStartup]
set "sdk=%~f1"
if not defined sdk set "sdk=%~dp0..\windows-simple"
rem Prefer a complete Release build. Windows Simple's standard setup builds Debug.
set "cfg=Release"
if /i "%~2"=="-Debug" set "cfg=Debug"
:select
if exist "%sdk%\include\app\acme\_start.h" (
    set "headers=%sdk%\include\app"
    set "os=%sdk%\include\windows"
    set "bin=%sdk%\bin\x64\%cfg%"
    set "libs=%sdk%\lib\x64\%cfg%"
) else (
    set "headers=%sdk%\source\app"
    set "os=%sdk%\operating_system\operating_system-windows"
    set "bin=%sdk%\build\windows\x64\%cfg%"
    set "libs=%sdk%\build\windows\x64\%cfg%"
)
if not exist "%libs%\berg.lib" goto :incomplete
if not exist "%headers%\berg\_.h" goto :missing
if not exist "%headers%\aura\graphics\image\drawing.h" goto :missing
for %%i in (acme apex aqua aura axis berg acme_windows acme_windows_common draw2d_gdiplus imaging_wic windowing_win32) do if not exist "%bin%\%%i.dll" goto :incomplete
if exist "%sdk%\source\app\acme\_start.h" (
    for %%i in (node_windows operating_ambient_windows experience_core write_text_win32 database_sqlite3 sqlite iconv unac zlib libssl-3-x64 libcrypto-3-x64) do if not exist "%bin%\%%i.dll" goto :incomplete
)

rem Locate the Visual Studio 2026 x64 compiler and Windows SDK.
set "locator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "vs="
if not exist "%locator%" goto :tools
pushd "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer" || goto :tools
for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -version "[18.0,19.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vs=%%i"
popd
if not defined vs goto :tools
call "%vs%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64
if errorlevel 1 goto :tools

rem Match the headers and runtime used by the selected x64 solution.
set "INCLUDE=%headers%\..;%headers%;%headers%\_include;%INCLUDE%"
set "INCLUDE=%os%\include\configuration_selection\%cfg%;%os%\configuration;%os%\include;%os%;%INCLUDE%"
if exist "%sdk%\port\include" set "INCLUDE=%sdk%\port\include;%INCLUDE%"
set "LIB=%libs%;%LIB%"
echo Building Ghost Run with CA2 %cfg% x64
set "flags=/nologo /std:c++20 /utf-8 /O2 /EHa /bigobj /D_UNICODE /DUNICODE"
if /i "%cfg%"=="Debug" (set "flags=%flags% /MDd /Zi") else (set "flags=%flags% /MD /DNDEBUG")
set "libs=berg.lib axis.lib aura.lib aqua.lib apex.lib acme.lib user32.lib"
for %%i in ("%~2" "%~3") do if /i "%%~i"=="-TraceStartup" set "flags=%flags% /DCA2_STARTUP_TRACE=1"

if not exist "%~dp0out\" mkdir "%~dp0out" || exit /b 1
pushd "%~dp0out" || exit /b 1
if not exist "track.png" copy /y "..\track.png" . >nul || goto :failed
call "..\..\pack_matter.cmd" "_matter.zip" ghost-run || goto :failed
rc.exe /nologo /fo matter.res "..\__implement\matter.rc" || goto :failed
for %%i in ("..\..\_matter\ghost-run\_std\_std\challenge\*.ghost") do if not exist "%%~nxi" copy /y "%%~fi" . >nul || goto :failed
cl.exe %flags% /LD /D_WINDLL ..\application.cpp ..\race_frame.cpp ..\impact.cpp ..\race.cpp ..\coast.cpp /Feghost_run.dll /link %libs% || goto :failed
cl.exe %flags% ..\main.cpp matter.res /FeGhostRun.exe /link /SUBSYSTEM:WINDOWS ghost_run.lib %libs% || goto :failed

rem Include runtime plugins as well as the DLLs named by the linker.
for %%i in ("%bin%\*.dll") do if /i not "%%~nxi"=="app_simple_drawing.dll" if /i not "%%~nxi"=="ghost_run.dll" (
    copy /y "%%~fi" . >nul || goto :failed
)
popd
echo Built "%~dp0out\GhostRun.exe"
exit /b 0

:incomplete
if /i "%cfg%"=="Debug" goto :missing
if /i "%~2"=="-Release" goto :missing
set "cfg=Debug"
goto :select

:missing
echo Check the %cfg% x64 developer package or build windows-simple before continuing.
exit /b 1

:tools
echo Install Visual Studio 2026 with Desktop development with C++ and a Windows SDK.
exit /b 1

:failed
popd
echo Build failed. Check the first error above and close any running copy of Ghost Run.
exit /b 1
