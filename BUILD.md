# Build Guide - Easy SRT Input

This guide explains how to compile the Easy SRT Input plugin from source. The process is transparent and uses standard Windows tools—no automated scripts.

## Prerequisites

You need:
- **Windows 10/11** with 64-bit system
- **Visual Studio 2022** with C++ workload (Community, Professional, or Enterprise)
- **CMake 3.16+** (can install via `winget install Kitware.CMake`)
- **OBS Studio 33.0.3** installed (or the dev DLLs available)
- **FFmpeg headers** matching OBS's bundled FFmpeg (version 8.1)
- **Inno Setup 6** (for building the installer)
- **Git** for Windows

### Quick install of missing tools (Windows):

```powershell
# Install CMake if missing
winget install Kitware.CMake

# Install Inno Setup if missing
winget install JRSoftware.InnoSetup
```

## Step 1: Prepare Dependencies

Dependencies go in a `deps/` folder at the repository root with this structure:
```
deps/
├── lib/              (import libraries - generated later)
├── obs-studio/       (libobs headers)
└── ffmpeg/           (FFmpeg headers)
```

### 1.1 Download libobs headers

Download the libobs headers from OBS Studio 33.0.3:

```bash
git clone --depth 1 --branch 33.0.3 --filter=blob:none --sparse ^
  https://github.com/obsproject/obs-studio.git deps/obs-studio
cd deps/obs-studio
git sparse-checkout set --no-cone /libobs
cd ../..
```

If sparse-checkout fails, download the full repository instead (larger but reliable):
```bash
git clone --depth 1 --branch 33.0.3 https://github.com/obsproject/obs-studio.git deps/obs-studio
```

### 1.2 Create obsconfig.h

The obs-studio headers need a configuration file. Create it manually:

```
File: deps/obs-studio/libobs/obsconfig.h
```

Content:
```c
#pragma once
#define OBS_DATA_PATH "data"
#define OBS_INSTALL_PREFIX ""
#define OBS_PLUGIN_DESTINATION "obs-plugins/64bit"
```

### 1.3 Download FFmpeg headers

Download FFmpeg headers matching the version bundled with OBS:

```bash
git clone --depth 1 --branch n8.1 --filter=blob:none --sparse ^
  https://github.com/FFmpeg/FFmpeg.git deps/ffmpeg
cd deps/ffmpeg
git sparse-checkout set --no-cone /libavutil /libavcodec /libavformat /libswscale /libswresample
cd ../..
```

Or download the full repo if sparse-checkout fails:
```bash
git clone --depth 1 --branch n8.1 https://github.com/FFmpeg/FFmpeg.git deps/ffmpeg
```

### 1.4 Create avconfig.h

FFmpeg headers need a configuration file. Create it manually:

```
File: deps/ffmpeg/libavutil/avconfig.h
```

Content:
```c
#ifndef AVUTIL_AVCONFIG_H
#define AVUTIL_AVCONFIG_H
#define AV_HAVE_BIGENDIAN 0
#define AV_HAVE_FAST_UNALIGNED 1
#endif
```

## Step 2: Generate Import Libraries

The plugin links against OBS Studio's DLLs. We need to generate MSVC import libraries (.lib files) from the DLLs.

### 2.1 Locate your OBS installation

- Default path: `C:\Program Files\obs-studio`
- Or use a custom path where you installed OBS

Verify that this directory contains `bin\64bit\obs.dll`.

### 2.2 Generate import libraries manually

Use these commands in **Command Prompt** (run as Administrator):

```batch
REM Set paths
set "OBS_BIN=C:\Program Files\obs-studio\bin\64bit"
set "DEPS_LIB=deps\lib"

REM Create output directory
if not exist "%DEPS_LIB%" mkdir "%DEPS_LIB%"

REM Setup Visual Studio environment
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

REM Generate .def files and import libraries for each DLL
REM For each DLL, extract exports to a .def file, then create a .lib from it

REM obs.dll
dumpbin /nologo /exports "%OBS_BIN%\obs.dll" > "%temp%\obs.txt"
findstr "^[ ]*[0-9]" "%temp%\obs.txt" | (
  echo LIBRARY obs.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\obs.txt"') do echo %%x
) > "%DEPS_LIB%\obs.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\obs.def" /out:"%DEPS_LIB%\obs.lib"

REM avcodec-62.dll
dumpbin /nologo /exports "%OBS_BIN%\avcodec-62.dll" > "%temp%\avcodec.txt"
findstr "^[ ]*[0-9]" "%temp%\avcodec.txt" | (
  echo LIBRARY avcodec-62.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\avcodec.txt"') do echo %%x
) > "%DEPS_LIB%\avcodec-62.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\avcodec-62.def" /out:"%DEPS_LIB%\avcodec-62.lib"

REM avformat-62.dll
dumpbin /nologo /exports "%OBS_BIN%\avformat-62.dll" > "%temp%\avformat.txt"
findstr "^[ ]*[0-9]" "%temp%\avformat.txt" | (
  echo LIBRARY avformat-62.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\avformat.txt"') do echo %%x
) > "%DEPS_LIB%\avformat-62.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\avformat-62.def" /out:"%DEPS_LIB%\avformat-62.lib"

REM avutil-60.dll
dumpbin /nologo /exports "%OBS_BIN%\avutil-60.dll" > "%temp%\avutil.txt"
findstr "^[ ]*[0-9]" "%temp%\avutil.txt" | (
  echo LIBRARY avutil-60.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\avutil.txt"') do echo %%x
) > "%DEPS_LIB%\avutil-60.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\avutil-60.def" /out:"%DEPS_LIB%\avutil-60.lib"

REM swscale-9.dll
dumpbin /nologo /exports "%OBS_BIN%\swscale-9.dll" > "%temp%\swscale.txt"
findstr "^[ ]*[0-9]" "%temp%\swscale.txt" | (
  echo LIBRARY swscale-9.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\swscale.txt"') do echo %%x
) > "%DEPS_LIB%\swscale-9.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\swscale-9.def" /out:"%DEPS_LIB%\swscale-9.lib"

REM swresample-6.dll
dumpbin /nologo /exports "%OBS_BIN%\swresample-6.dll" > "%temp%\swresample.txt"
findstr "^[ ]*[0-9]" "%temp%\swresample.txt" | (
  echo LIBRARY swresample-6.dll
  echo EXPORTS
  for /f "tokens=4" %%x in ('findstr /R "^[ ]*[0-9]"' "%temp%\swresample.txt"') do echo %%x
) > "%DEPS_LIB%\swresample-6.def"
lib /nologo /machine:x64 /def:"%DEPS_LIB%\swresample-6.def" /out:"%DEPS_LIB%\swresample-6.lib"

echo Done. Check deps\lib for .lib files
```

**Simpler approach**: If the commands above seem complex, you can use a helper script. We provide `generate-libs.bat` for convenience (optional):

```batch
.\generate-libs.bat "C:\Program Files\obs-studio\bin\64bit" "deps\lib"
```

After running either approach, verify that `deps\lib\` contains these 6 files:
- `obs.lib`
- `avcodec-62.lib`
- `avformat-62.lib`
- `avutil-60.lib`
- `swscale-9.lib`
- `swresample-6.lib`

## Step 3: Configure CMake

Configure the build using CMake:

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

Adjust the generator if you use a different Visual Studio version:
- Visual Studio 2022: `"Visual Studio 17 2022"`
- Visual Studio 2019: `"Visual Studio 16 2019"`

## Step 4: Build the Plugin DLL

Compile the plugin in Release mode:

```bash
cmake --build build --config Release
```

The compiled DLL will be at: `build/Release/easy-srt-input.dll`

## Step 5: Build the Installer (Optional)

To create a Windows installer (.exe):

```bash
"C:\Program Files\Inno Setup 6\ISCC.exe" installer/easy-srt-input.iss
```

The installer will be created at: `out/easy-srt-input-setup.exe`

## Troubleshooting

### "obs.dll not found" or "Cannot find path"
- Verify OBS Studio is installed in the expected location
- Run `dir "C:\Program Files\obs-studio\bin\64bit"` to check
- If OBS is in a custom location, adjust the path in Step 2

### "Visual Studio not found"
- Verify Visual Studio 2022 (or 2019) is installed with C++ workload
- Run `vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64` to check
- Adjust vcvars64.bat path if VS is in a custom location

### "CMake not found"
- Install CMake: `winget install Kitware.CMake`
- Restart Command Prompt after installation
- Verify: `cmake --version`

### "git sparse-checkout failed"
- Not all git versions support sparse-checkout
- Use the full clone fallback commands provided in Step 1

### "Inno Setup not found"
- Install Inno Setup: `winget install JRSoftware.InnoSetup`
- Verify: `"C:\Program Files\Inno Setup 6\ISCC.exe"` exists

### Build fails with linking errors
- Verify all 6 .lib files exist in `deps/lib/`
- Regenerate them following Step 2
- Check that CMakeLists.txt can find them: `cmake --debug-output`

### Rebuilding after changes
To do a clean rebuild:
```bash
rm -r build          # Remove build directory
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Summary of File Locations

```
obs-srt-input/                      (repository root)
├── CMakeLists.txt                  (build configuration)
├── BUILD.md                         (this file)
├── README.md
├── src/                             (source code)
├── installer/                       (Inno Setup config)
└── deps/                            (dependencies - you create these)
    ├── lib/                         (generated .lib files)
    │   ├── obs.lib
    │   ├── avcodec-62.lib
    │   ├── avformat-62.lib
    │   ├── avutil-60.lib
    │   ├── swscale-9.lib
    │   └── swresample-6.lib
    ├── obs-studio/                  (libobs headers)
    │   └── libobs/
    └── ffmpeg/                      (FFmpeg headers)
        ├── libavutil/
        ├── libavcodec/
        ├── libavformat/
        ├── libswscale/
        └── libswresample/
```

## For CI/CD (GitHub Actions)

This repository's GitHub Actions workflow does NOT automatically download dependencies or compile. The workflow step must be configured manually by the maintainer to:

1. Download and extract OBS Studio binaries
2. Clone libobs and FFmpeg headers
3. Generate import libraries
4. Run CMake configure and build
5. Build installer

See `.github/workflows/build.yml` for the current configuration.

---

**Last Updated**: 2026-12-01
**Tested with**: OBS Studio 33.0.3, FFmpeg 8.1, Visual Studio 2022, CMake 3.27
