@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Usage: build.cmd [path-to-sdk] [-TraceStartup]
set "sdk=%~f1"
if not defined sdk set "sdk=%~dp0..\windows-simple"
set "cfg=Debug"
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
if not exist "%libs%\berg.lib" goto :missing
if not exist "%headers%\berg\_.h" goto :missing
for %%i in (acme apex aqua aura axis berg acme_windows acme_windows_common) do if not exist "%bin%\%%i.dll" goto :missing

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

rem Match the headers and runtime used by the Debug x64 solution.
set "INCLUDE=%headers%\..;%headers%;%headers%\_include;%INCLUDE%"
set "INCLUDE=%os%\include\configuration_selection\%cfg%;%os%\configuration;%os%\include;%os%;%INCLUDE%"
if exist "%sdk%\port\include" set "INCLUDE=%sdk%\port\include;%INCLUDE%"
set "LIB=%libs%;%LIB%"
set "flags=/nologo /std:c++20 /utf-8 /MDd /O2 /Zi /EHa /bigobj /D_UNICODE /DUNICODE"
set "libs=berg.lib axis.lib aura.lib aqua.lib apex.lib acme.lib user32.lib"
if /i "%~2"=="-TraceStartup" set "flags=%flags% /DCA2_STARTUP_TRACE=1"

if not exist "%~dp0out\" mkdir "%~dp0out" || exit /b 1
pushd "%~dp0out" || exit /b 1
call "..\..\pack_matter.cmd" "_matter.zip" frame-inspector || goto :failed
rc.exe /nologo /fo matter.res "..\__implement\matter.rc" || goto :failed
cl.exe %flags% /LD /D_WINDLL ..\application.cpp ..\inspector_frame.cpp ..\impact.cpp /Feframe_inspector.dll /link %libs% || goto :failed
cl.exe %flags% ..\main.cpp matter.res /FeFrameInspector.exe /link /SUBSYSTEM:WINDOWS frame_inspector.lib %libs% || goto :failed

rem Include runtime plugins as well as the DLLs named by the linker.
for %%i in ("%bin%\*.dll") do if /i not "%%~nxi"=="app_simple_drawing.dll" if /i not "%%~nxi"=="frame_inspector.dll" (
    copy /y "%%~fi" . >nul || goto :failed
)
popd
echo Built "%~dp0out\FrameInspector.exe"
exit /b 0

:missing
echo Check the Debug x64 developer package or build windows-simple before continuing.
exit /b 1

:tools
echo Install Visual Studio 2026 with Desktop development with C++ and a Windows SDK.
exit /b 1

:failed
popd
echo Build failed. Check the first error above and close any running copy of Frame Inspector.
exit /b 1
