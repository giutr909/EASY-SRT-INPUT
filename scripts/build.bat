@echo off
setlocal enabledelayedexpansion

REM Build script for Easy SRT Input
REM This script:
REM 1. Runs setup-deps.bat if deps\lib doesn't exist
REM 2. Configures CMake build
REM 3. Builds the plugin DLL
REM 4. Builds the Windows installer

set "root=%~dp0\.."
cd /d "%root%"

REM Check if dependencies are set up
if not exist "deps\lib" (
    echo Setting up dependencies...
    call "%~dp0setup-deps.bat" || exit /b 1
)

echo.
echo Configuring CMake build...
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
if errorlevel 1 (
    echo ERROR: CMake configure failed
    exit /b 1
)

echo.
echo Building plugin DLL...
cmake --build build --config Release
if errorlevel 1 (
    echo ERROR: Build failed
    exit /b 1
)

echo.
echo Building Windows installer...

REM Find Inno Setup 6
set "iscc="
if exist "%LocalAppData%\Programs\Inno Setup 6\ISCC.exe" (
    set "iscc=%LocalAppData%\Programs\Inno Setup 6\ISCC.exe"
) else if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" (
    set "iscc=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
) else if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" (
    set "iscc=%ProgramFiles%\Inno Setup 6\ISCC.exe"
)

if not defined iscc (
    echo ERROR: Inno Setup 6 not found
    echo Install with: winget install JRSoftware.InnoSetup
    exit /b 1
)

"!iscc!" "installer\easy-srt-input.iss"
if errorlevel 1 (
    echo ERROR: Installer build failed
    exit /b 1
)

echo.
echo SUCCESS: Installer built at: %root%\out\easy-srt-input-setup.exe
