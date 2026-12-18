@echo off
rem Vice Patch - builds and runs the updater's checks (tests\update_test.cpp). Needs the same compiler as build.bat.
setlocal EnableExtensions
cd /d "%~dp0"
where cl >nul 2>&1
if not errorlevel 1 goto have_cl
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
if not defined VCVARS ( echo Visual Studio's C++ compiler was not found. & exit /b 1 )
call "%VCVARS%" >nul
:have_cl
mkdir build\test 2>nul
cl /nologo /std:c++17 /EHsc /MT /utf-8 /W3 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Isrc /Fo"build\test\\" /Fe"build\test\update_test.exe" tests\update_test.cpp src\shared\update\version.cpp src\shared\update\json.cpp src\shared\update\crypto.cpp src\shared\update\files.cpp src\shared\update\registry.cpp src\shared\update\notes.cpp bcrypt.lib
if errorlevel 1 exit /b 1
build\test\update_test.exe
