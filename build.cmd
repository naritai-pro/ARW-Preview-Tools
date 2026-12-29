@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not defined VSCMD_VER call :tools
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" goto :fail
if not exist build mkdir build
pushd build || goto :fail
set "CXXFLAGS=/nologo /std:c++17 /O2 /MT /W4 /permissive- /utf-8 /EHsc /GS /guard:cf /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00"
set "LIBS=ole32.lib oleaut32.lib uuid.lib gdi32.lib user32.lib comctl32.lib windowscodecs.lib shlwapi.lib shell32.lib propsys.lib advapi32.lib bcrypt.lib"
set "HARDEN=/guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA"
rc /nologo /fo ArwShell.res ..\explorer\ArwShell.rc || goto :fail
cl %CXXFLAGS% /LD ..\explorer\ArwShell.cpp ..\explorer\Decode.cpp ..\explorer\Preview.cpp ArwShell.res %LIBS% /link /out:ArwShell.dll /def:..\explorer\ArwShell.def %HARDEN% || goto :fail
pushd ..\viewer
rc /nologo /fo ..\build\Bridge.res Bridge.rc || goto :fail
popd
cl %CXXFLAGS% ..\viewer\Bridge.cpp ..\viewer\Extract.cpp Bridge.res %LIBS% /link /subsystem:windows /out:ArwPhotoBridge.exe %HARDEN% || goto :fail
cl %CXXFLAGS% /I..\explorer ..\tests\Check.cpp %LIBS% /link /out:Check.exe %HARDEN% || goto :fail
cl %CXXFLAGS% /I..\viewer ..\tests\CheckExtract.cpp ..\viewer\Extract.cpp %LIBS% /link /out:CheckExtract.exe %HARDEN% || goto :fail
popd
if /i not "%~1"=="components" call installer\build.cmd
if errorlevel 1 goto :fail
popd
exit /b 0

:tools
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq tokens=*" %%v in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%v"
if not defined VSDIR exit /b 1
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -host_arch=x64 -arch=x64
exit /b %errorlevel%

:fail
echo Build failed. Please check for the x64 MSVC tools, Windows SDK, and errors above.
exit /b 1
