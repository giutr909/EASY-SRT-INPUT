@echo off
setlocal enabledelayedexpansion

REM Prepares the build dependencies in .\deps:
REM - libobs headers (obs-studio tag)
REM - FFmpeg public headers (tag matching the FFmpeg bundled with OBS)
REM - MSVC import libraries generated from the DLLs of an installed OBS Studio

set "ObsDir=C:\Program Files\obs-studio"
set "ObsTag=33.0.3"
set "FFmpegTag=n8.1"

REM Parse command-line arguments
if not "%~1"=="" (
    if "%~1"=="-ObsDir" (
        set "ObsDir=%~2"
    )
)

set "root=%~dp0\.."
set "deps=%root%\deps"
set "bin=%ObsDir%\bin\64bit"

if not exist "%bin%\obs.dll" (
    echo ERROR: obs.dll not found in %bin%
    echo Install OBS Studio 33+ or pass -ObsDir C:\path\to\obs
    exit /b 1
)

if not exist "%deps%" mkdir "%deps%"

cd /d "%root%"

REM --- libobs headers ---
set "obsSrc=%deps%\obs-studio"
if not exist "%obsSrc%\libobs\obs.h" (
    echo Fetching libobs headers %ObsTag%...
    if exist "%obsSrc%" rmdir /s /q "%obsSrc%"
    git clone --quiet --depth 1 --branch %ObsTag% --filter=blob:none --sparse ^
        https://github.com/obsproject/obs-studio.git "%obsSrc%" || (
        echo ERROR: git clone failed
        exit /b 1
    )
    cd /d "%obsSrc%"
    git sparse-checkout set --no-cone "/libobs/**/*.h" "/libobs/obs-config.h" || (
        echo ERROR: sparse-checkout failed
        exit /b 1
    )
    cd /d "%root%"
)

set "obsconfig=%obsSrc%\libobs\obsconfig.h"
if not exist "%obsconfig%" (
    (
        echo #pragma once
        echo #define OBS_DATA_PATH "data"
        echo #define OBS_INSTALL_PREFIX ""
        echo #define OBS_PLUGIN_DESTINATION "obs-plugins/64bit"
    ) > "%obsconfig%"
)

REM --- FFmpeg headers ---
set "ffSrc=%deps%\ffmpeg"
if not exist "%ffSrc%\libavformat\avformat.h" (
    echo Fetching FFmpeg headers %FFmpegTag%...
    if exist "%ffSrc%" rmdir /s /q "%ffSrc%"
    git clone --quiet --depth 1 --branch %FFmpegTag% --filter=blob:none --sparse ^
        https://github.com/FFmpeg/FFmpeg.git "%ffSrc%" || (
        echo ERROR: git clone failed
        exit /b 1
    )
    cd /d "%ffSrc%"
    git sparse-checkout set --no-cone "/libavutil/*.h" "/libavutil/*/*.h" ^
        "/libavcodec/*.h" "/libavformat/*.h" "/libswscale/*.h" "/libswresample/*.h" || (
        echo ERROR: sparse-checkout failed
        exit /b 1
    )
    cd /d "%root%"
)

set "avconfig=%ffSrc%\libavutil\avconfig.h"
if not exist "%avconfig%" (
    (
        echo #ifndef AVUTIL_AVCONFIG_H
        echo #define AVUTIL_AVCONFIG_H
        echo #define AV_HAVE_BIGENDIAN 0
        echo #define AV_HAVE_FAST_UNALIGNED 1
        echo #endif
    ) > "%avconfig%"
)

REM --- import libraries ---
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%vswhere%" (
    echo ERROR: vswhere.exe not found
    echo Install Visual Studio with C++ workload
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%vswhere%" -latest -products * ^
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 ^
    -property installationPath`) do (
    set "vsPath=%%i"
)

if not defined vsPath (
    echo ERROR: Visual Studio with C++ x64 toolset not found
    exit /b 1
)

set "vcvars=%vsPath%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%vcvars%" (
    echo ERROR: vcvars64.bat not found at %vcvars%
    exit /b 1
)

set "libDir=%deps%\lib"
if not exist "%libDir%" mkdir "%libDir%"

call "%vcvars%" >nul 2>&1 || (
    echo ERROR: Visual Studio environment setup failed
    exit /b 1
)

for %%p in (obs.dll avcodec-*.dll avformat-*.dll avutil-*.dll swscale-*.dll swresample-*.dll) do (
    if not exist "%bin%\%%p" (
        echo ERROR: %%p not found in %bin%
        exit /b 1
    )
    for %%f in ("%bin%\%%p") do (
        call :makeLib "%%~ff" "%%~nf" || exit /b 1
    )
)

del /q "%libDir%\_exports.txt" >nul 2>&1

echo.
echo Dependencies ready in %deps%
exit /b 0

:makeLib
dumpbin /nologo /exports "%~1" > "%libDir%\_exports.txt" || exit /b 1
findstr /R "^[ ]*[0-9]" "%libDir%\_exports.txt" >nul || exit /b 1
(
    echo LIBRARY %~nx1
    echo EXPORTS
    for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]" "%libDir%\_exports.txt"') do echo %%x
) > "%libDir%\%~2.def"
lib /nologo /machine:x64 /def:"%libDir%\%~2.def" /out:"%libDir%\%~2.lib" || exit /b 1
echo   %~nx1: import library created
exit /b 0
