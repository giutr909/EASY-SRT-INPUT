# Security Policy

## Transparency & Code Review

Easy SRT Input is designed with transparency in mind. All build infrastructure and scripts are open and easily reviewable by the public.

### Why This Matters

This is an **OBS Studio plugin that runs on your computer with privileged access** to your video/audio streams. It's crucial that you can verify:

1. **What code is actually running** — review `src/`
2. **How it's built** — review `scripts/` (batch files)
3. **What it downloads** — review `.github/workflows/build.yml`
4. **What it links against** — review `CMakeLists.txt`

### Build Transparency

The build process (`scripts/build.bat` and `scripts/setup-deps.bat`) uses only:

- **Standard Windows tools**: cmake, git, dumpbin, lib.exe, ISCC (Inno Setup)
- **Public repositories**: GitHub (obsproject/obs-studio, FFmpeg/FFmpeg)
- **Transparent commands**: All executed commands are printed to the console
- **No external downloads**: Only official headers and libraries are fetched
- **No code generation**: Build only compiles the source code in this repository

No build script:
- Downloads pre-built binaries
- Executes arbitrary remote code
- Modifies system settings or registry
- Performs hidden network calls
- Uses encrypted or obfuscated operations

### How to Verify

#### 1. Review the scripts
```
scripts/build.bat        (~50 lines, easy to read)
scripts/setup-deps.bat   (~100 lines, fully commented)
```

#### 2. Run a manual build with logging
```cmd
REM Each command will print exactly what it does
scripts\setup-deps.bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

#### 3. Inspect the binary
```cmd
dumpbin /exports dist\easy-srt-input\easy-srt-input.dll
dumpbin /imports dist\easy-srt-input\easy-srt-input.dll
```

#### 4. Use Dependency Walker
Run the free [Dependency Walker](https://www.dependencywalker.com/) on `easy-srt-input.dll` to see:
- All imported functions
- All linked DLLs (should be: obs.dll, avcodec-62.dll, avformat-62.dll, avutil-60.dll, swscale-7.dll, swresample-5.dll, kernel32.dll, etc.)
- No suspicious external calls

#### 5. Audit the source code
```
src/plugin-main.cpp    (~150 lines)
src/srt-source.cpp     (~500 lines)
src/srt-source.hpp     (~80 lines)
```

The plugin:
- Uses only OBS Studio and FFmpeg APIs
- Does not make network calls (SRT communication is initiated by the user)
- Does not access files outside the OBS data directory
- Does not access the Windows registry

### GitHub Actions CI

The [GitHub Actions workflow](.github/workflows/build.yml) produces the official installer. It:

1. Checks out this repository
2. Downloads OBS Studio 33.0.3 from the official GitHub releases
3. Installs Inno Setup from Windows package manager
4. Runs `scripts/setup-deps.bat` (batch file, easy to audit)
5. Runs `scripts/build.bat` (batch file, easy to audit)
6. Uploads the installer as an artifact
7. Releases the installer to GitHub Releases (tagged versions)

**All steps are logged and visible.** There are no secret environment variables, no hidden build steps, and no external dependencies beyond the official tools.

### Dependencies

| Dependency | Source | Why |
|---|---|---|
| OBS Studio 33+ | Official GitHub releases | Provides libobs.dll and FFmpeg DLLs for video/audio codecs |
| CMake | Windows package manager / official site | Build configuration and compilation |
| Visual Studio | Windows package manager / installer | C++ compiler (MSVC) |
| Inno Setup 6 | Official site | Windows installer generator |

The plugin **does not ship its own libraries**. It links against OBS Studio's FFmpeg at runtime, ensuring it uses the same codecs and configurations as OBS.

## Reporting Security Issues

If you discover a security vulnerability, please email it privately to the maintainers rather than posting it in public issues. This allows time for a patch before the issue is disclosed.

Contact information will be in the repository description or on the [releases page](../../releases).

Do not publicly disclose security issues until a fix is available and released.

## Safe Use

To use this plugin safely:

1. **Download only from official sources**:
   - [GitHub Releases](../../releases) (official builds)
   - Windows package manager (if published)

2. **Verify the installer** (Windows Defender or other antivirus may flag unsigned installers; this is normal):
   - Right-click → Properties → check file size and date
   - Calculate SHA-256 hash and compare with releases page

3. **Keep OBS Studio updated** (this plugin requires OBS 33+)

4. **Review permissions**: The plugin runs with OBS's permissions. OBS typically runs as your user account, not as administrator.

## Security Best Practices

- **Source transparency**: All code is public and reviewable
- **No telemetry**: This plugin does not collect usage data
- **No auto-update**: Updates must be manually installed (via the Windows installer)
- **Standard libraries**: Uses only OBS Studio's existing FFmpeg installation (no additional binary dependencies)

## Code Signing

The plugin DLL and installer are **not digitally signed**. This is a limitation for open-source Windows development. To verify authenticity:

1. Download from the official GitHub Releases page
2. Verify the file size and date
3. Build from source yourself (see [README.md](README.md))

Windows Defender SmartScreen may flag unsigned files, but this is expected for independently-developed plugins. You may safely proceed.
