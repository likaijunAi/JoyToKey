@echo off
setlocal

set "QT_DIR=D:\Qt\6.8.3\msvc2022_64"
set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"

echo ============================================
echo  JoyToKey - Configure + Build (MSVC x64)
echo  Qt: %QT_DIR%
echo ============================================

if not exist "%CMAKE_EXE%" (
    echo [ERROR] CMake not found: %CMAKE_PATH%
    exit /b 1
)
if not exist "%QT_DIR%\lib\cmake\Qt6\Qt6Config.cmake" (
    echo [ERROR] Qt6 not found at %QT_DIR%
    exit /b 1
)

echo [1/2] Configuring...
"%CMAKE_EXE%" -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="%QT_DIR%"
if errorlevel 1 (
    echo Configure failed.
    exit /b 1
)

echo [2/2] Building Release...
"%CMAKE_EXE%" --build build --config Release
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)

echo.
echo Done: build\Release\JoyToKey.exe
