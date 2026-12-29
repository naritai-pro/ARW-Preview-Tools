@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not defined VSCMD_VER (
  call :findTools || goto fail
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto fail
if not exist "..\build\ArwShell.dll" goto fail
if not exist "..\build\ArwPhotoBridge.exe" goto fail
rc /nologo /fo "..\build\Setup.res" Setup.rc || goto fail
cl /nologo /std:c++17 /utf-8 /permissive- /EHsc /MT /W4 /O2 /GS /guard:cf ^
 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DNOMINMAX /DWIN32_LEAN_AND_MEAN ^
 /Fo"..\build\Setup.obj" Setup.cpp "..\build\Setup.res" ^
 shell32.lib user32.lib advapi32.lib ole32.lib comctl32.lib uuid.lib ^
 /link /SUBSYSTEM:WINDOWS /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA ^
 /MANIFEST:EMBED /MANIFESTINPUT:Setup.manifest /OUT:"..\build\ARW-Preview-Setup-x64.exe" || goto fail
popd
exit /b 0

:findTools
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq tokens=*" %%v in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%v"
if not defined VSDIR exit /b 1
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -host_arch=x64 -arch=x64
exit /b %errorlevel%

:fail
echo Setup build failed. Build both x64 payloads first and install the desktop C++ tools.
popd
exit /b 1
