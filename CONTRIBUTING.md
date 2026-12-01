# Contributing to Easy SRT Input

## Code Review & Security

This project prioritizes transparency and code review. All build scripts are written in plain text and easily reviewable.

### Build Scripts Security

The build scripts (`scripts/build.bat` and `scripts/setup-deps.bat`) use only standard Windows tools and transparent commands:

- **`git`**: Clones specific repositories and tags (libobs and FFmpeg headers)
- **`cmake`**: Configures the C++ build
- **`dumpbin`**: Extracts exported symbols from DLLs (standard Windows SDK tool)
- **`lib.exe`**: Generates import libraries from symbol definitions (standard MSVC tool)
- **`ISCC.exe`**: Builds the Windows installer (Inno Setup)

No scripts execute arbitrary code, download unsigned binaries, or perform system modifications. All commands are logged to the console.

### Reviewing the Build

1. **Read the scripts**: Both batch files are small (<150 lines) and clearly commented.
2. **Run with logging**: Scripts print each command and its output.
3. **Manual build**: Follow "Build from source" in [README.md](README.md) to build step-by-step.
4. **Inspect dependencies**: Downloaded headers are used only by CMake; the source code links against them.
5. **Check the binary**: The compiled `easy-srt-input.dll` is a standard Windows DLL; use tools like `dumpbin` or Dependency Walker to inspect it.

### Why batch files, not PowerShell?

Batch files (`.bat`) are simpler, more transparent, and have fewer security concerns:
- Lower learning curve for auditing
- Commands are executed as-is (no object pipelines)
- No advanced scripting features that could hide malicious code
- Standard Windows tooling, widely understood and trusted

### Source Code

The plugin source is in `src/` (C++17). Key files:
- `plugin-main.cpp`: Plugin entry point
- `srt-source.cpp/hpp`: Main SRT source implementation

Build output (DLL and installer) is generated in:
- `build/`: CMake build directory
- `dist/`: Staged plugin files
- `out/`: Final installer

## Building locally

```cmd
# One-command build
.\scripts\build.bat

# Or, manual steps for inspection
.\scripts\setup-deps.bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
"C:\Program Files\Inno Setup 6\ISCC.exe" installer\easy-srt-input.iss
```

For more details, see [README.md](README.md).

## Submitting changes

1. **Fork & clone** this repository
2. **Create a branch** for your feature or fix
3. **Make changes** to source code in `src/` or resources in `data/`, `resources/`, or `installer/`
4. **Build locally** using `.\scripts\build.bat` to verify
5. **Commit & push** to your fork
6. **Submit a pull request** to the main repository

Include a clear description of:
- What the change does
- Why it's needed
- How it was tested

## Translations

To add a new language:

1. Copy `data/locale/en-US.ini` to `data/locale/<language>.ini`
   - Use the BCP 47 language tag (e.g., `pt-BR` for Brazilian Portuguese, `es-ES` for Spanish Spain)
2. Translate all values while keeping the keys unchanged
3. Test with OBS: add the locale file and verify text appears correctly
4. Submit a pull request

Existing locales:
- `en-US`: English (United States)
- `pt-BR`: Português (Brasil)

## License

By contributing to this project, you agree that your contributions will be licensed under the same terms as the project: **GNU GPL v2 or later** (see [LICENSE](LICENSE)).
