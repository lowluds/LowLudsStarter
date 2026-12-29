@echo off
setlocal
set "archive=%~f1"
pushd "%~dp0.." || exit /b 1
rem CA2 detects embedded matter by looking for the shared app dedication.
for %%f in ("app\_matter\main\_std\_std\*.dedicatory") do set "marker=app/_matter/main/_std/_std/%%~nxf"
if not defined marker exit /b 1
tar.exe -a --options zip:hdrcharset=UTF-8 --exclude "*.ghost" -cf "%archive%" "%marker%" LowLudsStarter/_matter/%~2/_std/_std
set "result=%errorlevel%"
popd
exit /b %result%
