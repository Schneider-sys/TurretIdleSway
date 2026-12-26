@echo off
setlocal EnableExtensions

rem TurretIdleSway one-click build (MSVC x86, static CRT).
rem Output: dist\TurretIdleSway.dll
rem Logs, objects and import library: build\

set "ROOT=%~dp0"
cd /d "%ROOT%" || exit /b 1

rem YRpp / Syringe headers.
rem Default: ..\_tmp\gh\Phobos-YRpp relative to this script.
rem Override: set YRPP_DIR=<folder containing Syringe.h and Helpers\Macro.h>
if not defined YRPP_DIR set "YRPP_DIR=%ROOT%..\_tmp\gh\Phobos-YRpp"
if not exist "%YRPP_DIR%\Syringe.h" (
    echo [ERROR] Syringe.h / YRpp headers not found in "%YRPP_DIR%".
    echo         Set YRPP_DIR to the folder containing Syringe.h and Helpers\Macro.h.
    exit /b 1
)

set "BUILD_DIR=%ROOT%build"
set "DIST_DIR=%ROOT%dist"
set "LOG_FILE=%BUILD_DIR%\build.log"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "%BUILD_DIR%\obj" mkdir "%BUILD_DIR%\obj"
if not exist "%DIST_DIR%" mkdir "%DIST_DIR%"

rem Locate Visual Studio with vswhere instead of hard-coding an installation path.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe not found. Install Visual Studio Build Tools with the MSVC x86 toolchain.
    exit /b 1
)

set "VSINSTALL="
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
if not defined VSINSTALL (
    echo [ERROR] No Visual Studio installation with the MSVC x86 toolchain was found.
    exit /b 1
)

set "VCVARS=%VSINSTALL%\VC\Auxiliary\Build\vcvars32.bat"
if not exist "%VCVARS%" (
    echo [ERROR] vcvars32.bat not found under "%VSINSTALL%".
    exit /b 1
)
call "%VCVARS%" >nul 2>nul
if errorlevel 1 (
    echo [ERROR] vcvars32.bat failed.
    exit /b 1
)

set "SOURCES=src\Entry.cpp src\Core\DiagnosticLog.cpp src\Core\IniReader.cpp src\Features\IdleSway\SwayConfig.cpp src\Features\IdleSway\SwayMotion.cpp src\Features\IdleSway\SwayHooks.cpp"

cl /nologo /LD /O2 /EHsc /std:c++20 /GS- /MT /utf-8 ^
  /DSYR_VER=2 /DHAS_EXCEPTIONS=0 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS ^
  /D_WIN32_WINNT=0x0601 /DNTDDI_VERSION=0x06010000 ^
  /I "%YRPP_DIR%" /I "%ROOT%src" ^
  /Fo:build\obj\ /Fd:build\TurretIdleSway.pdb ^
  %SOURCES% ^
  /link /OUT:"dist\TurretIdleSway.dll" /INCREMENTAL:NO /IMPLIB:"build\TurretIdleSway.lib" > "%LOG_FILE%" 2>&1
set "BUILD_RESULT=%ERRORLEVEL%"

type "%LOG_FILE%"
if not "%BUILD_RESULT%"=="0" (
    echo [ERROR] build failed; see build\build.log
    exit /b %BUILD_RESULT%
)
if not exist "dist\TurretIdleSway.dll" (
    echo [ERROR] cl reported success but dist\TurretIdleSway.dll is missing.
    exit /b 1
)
echo [OK] dist\TurretIdleSway.dll built.
exit /b 0
