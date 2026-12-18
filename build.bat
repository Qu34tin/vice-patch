@echo off
rem Vice Patch - builds build\dist\VicePatch.dll with MSVC (Visual Studio or the Build Tools, with "Desktop development with C++").
rem The DLL is the whole mod: put it in Vodka's mods folder.
rem Sources: src\*.cpp, src\shared\*.cpp, src\shared\update\*.cpp and src\features\<name>\*.cpp. Each folder is compiled on its own, so two
rem features can have files with the same name.
setlocal EnableExtensions
cd /d "%~dp0"

where cl >nul 2>&1
if not errorlevel 1 goto have_cl
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_vswhere
rem Delayed expansion keeps the "Program Files (x86)" path from breaking the command line.
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
:no_vswhere
if not defined VCVARS (
  echo Visual Studio's C++ compiler was not found.
  exit /b 1
)
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VCVARS%" >nul
:have_cl

rmdir /s /q build\obj 2>nul
mkdir build\obj build\dist 2>nul
rem /MT puts the C runtime inside the DLL, so it has nothing to install beside it. /Brepro makes the same source give the same file.
set "CL_OPTS=/nologo /c /std:c++17 /O2 /EHsc /MT /utf-8 /W3 /Brepro /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Isrc"
call :compile src src
if errorlevel 1 goto fail
call :compile shared src\shared
if errorlevel 1 goto fail
call :compile shared-update src\shared\update
if errorlevel 1 goto fail
for /d %%D in (src\features\*) do (
  call :compile feature-%%~nxD "%%D"
  if errorlevel 1 goto fail
)
rem link does not expand wildcards in subfolders, so the object files go in a list.
(for /r build\obj %%F in (*.obj) do echo "%%F") > build\objects.rsp
link /nologo /DLL /MACHINE:X64 /Brepro /OUT:build\dist\VicePatch.dll @build\objects.rsp user32.lib gdi32.lib gdiplus.lib xinput.lib winhttp.lib bcrypt.lib ole32.lib shell32.lib
if errorlevel 1 goto fail
echo.
echo Built build\dist\VicePatch.dll
exit /b 0

:compile
mkdir "build\obj\%~1" 2>nul
if not exist "%~2\*.cpp" exit /b 0
cl %CL_OPTS% /Fo"build\obj\%~1\\" "%~2\*.cpp"
exit /b %errorlevel%

:fail
echo Build failed.
exit /b 1
