@echo off
rem Builds build\winzigizmo.lib and build\winzigizmo_test.exe with MSVC. Nothing else is needed.
setlocal
cd /d "%~dp0"

if defined VSCMD_VER goto :compile
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo MSVC not found & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1

:compile
if not exist build\obj mkdir build\obj
set "FLAGS=/nologo /std:c11 /O2 /W4 /WX /Iinclude"

cl %FLAGS% /c /Fobuild\obj\ src\*.c src\math\*.c src\handles\*.c src\interaction\*.c src\draw\*.c || exit /b 1
if exist build\winzigizmo.lib del build\winzigizmo.lib
lib /nologo /out:build\winzigizmo.lib build\obj\*.obj || exit /b 1
cl %FLAGS% /Fobuild\ /Febuild\winzigizmo_test.exe tests\winzigizmo_test.c build\winzigizmo.lib || exit /b 1

echo OK: build\winzigizmo.lib, build\winzigizmo_test.exe
