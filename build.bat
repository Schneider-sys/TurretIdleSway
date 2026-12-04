@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul 2>nul
if errorlevel 1 (
    echo [ERROR] vcvars32.bat not found / failed.
    exit /b 1
)
cd /d %~dp0
cl /nologo /LD /O2 /EHsc /std:c++20 /GS- /MT /utf-8 ^
  /DSYR_VER=2 /DHAS_EXCEPTIONS=0 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS ^
  /D_WIN32_WINNT=0x0601 /DNTDDI_VERSION=0x06010000 ^
  /I "D:\Toos\DSH_Works\_tmp\gh\Phobos-YRpp" ^
  TurretIdleSway.cpp ^
  /link /OUT:TurretIdleSway.dll /INCREMENTAL:NO
if errorlevel 1 (
    echo [ERROR] build failed.
    exit /b 1
)
echo [OK] TurretIdleSway.dll built.
