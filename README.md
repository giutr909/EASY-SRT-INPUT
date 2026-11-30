<<<<<<< Updated upstream
# Input SRT
=======
# Easy SRT Input
>>>>>>> Stashed changes

**English** | [Português (Brasil)](README.pt-BR.md)

**Easy SRT Input** is an open-source **OBS Studio** plugin that adds an SRT input source. It receives live [SRT](https://github.com/Haivision/srt) streams in **Caller**, **Listener** or **Rendezvous** mode, with configurable parameters.

It does not ship its own SRT or codec libraries: it uses the FFmpeg (built with libSRT) that is already bundled with OBS Studio.

## Compatibility

| Item | Supported |
|---|---|
| OS | Windows 10/11, 64-bit |
| OBS Studio | **33.0 or newer** (needs the bundled FFmpeg 8 / `avformat-62`) |
| Older OBS (<= 32) | Not supported |
| Linux / macOS | Not supported (the installer and build scripts are Windows-only) |
| Transport | SRT carrying MPEG-TS (the usual output of ffmpeg, vMix, OBS, encoders, etc.) |

## Install

1. Download `easy-srt-input-setup.exe` from the [Releases](../../releases) page (or build it, see below).
2. Close OBS Studio.
3. Run the installer as administrator. It finds OBS Studio automatically (no folder to choose) and copies:
   - `<OBS>\obs-plugins\64bit\easy-srt-input.dll`
   - `<OBS>\data\obs-plugins\easy-srt-input\locale\*.ini`
4. Open OBS Studio, click **+** in *Sources* and pick **Easy SRT Input**.

If OBS asks whether to start in Safe Mode after an unclean shutdown, choose **normal mode**; Safe Mode disables third-party plugins.

To uninstall, use *Windows Settings > Apps*.

## Usage

The properties dialog is dynamic: the fields shown depend on **SRT Type**.

| Field | Caller | Listener | Rendezvous |
|---|:-:|:-:|:-:|
| Host Name | yes | - | yes |
| IPv6 (checkbox) | - | yes | - |
| Latency (ms) | yes | yes | yes |
| Port | yes | yes | yes |
| Decoder Delay (ms) | yes | yes | yes |
| Stream ID | yes | yes | yes |
| Passphrase | yes | yes | yes |
| Key Length (32 / 24 / 16) | yes | yes | yes |
| Audio Track (All, Track 1-8) | yes | yes | yes |

- **Caller**: OBS connects to a remote SRT listener (Host Name + Port).
- **Listener**: OBS waits for a sender on the given Port (all interfaces; enable **IPv6** to also accept IPv6). Remember to allow the port in your firewall/router.
- **Rendezvous**: both sides connect to each other using the same Port.
- **Latency**: SRT receive latency (default 120 ms).
- **Decoder Delay**: extra delay applied before decoding (useful to sync with other sources).
- **Passphrase**: 10-64 characters. When set, **Key Length** is applied (16, 24 or 32 bytes). Leave empty for no encryption.
- **Audio Track**: *All* mixes every audio stream in the incoming MPEG-TS; *Track N* selects the Nth audio stream.
- The source reconnects automatically when the connection drops.



## Build from source

Requirements: Windows x64, Visual Studio with the C++ workload, CMake 3.20+, git, [Inno Setup 6](https://jrsoftware.org/isinfo.php) and OBS Studio 33+ installed (the build reads its libraries).

```powershell
.\scripts\build.ps1
```

This runs `scripts\setup-deps.ps1` (downloads libobs and FFmpeg headers, generates import libraries from the installed OBS), builds `easy-srt-input.dll` with CMake and produces `out\easy-srt-input-setup.exe`. A GitHub Actions workflow (`.github/workflows/build.yml`) does the same and attaches the installer to releases tagged `v*`.

## Project layout

```
src/         plugin source code (C++17)
data/locale/ UI strings (en-US, pt-BR)
resources/   Windows version resource
installer/   Inno Setup installer script
scripts/     dependency setup and build scripts
.github/     CI workflow
```

## Contributing

Issues and pull requests are welcome. Translations: add `data/locale/<lang>.ini` using the keys in `en-US.ini`.


## License

Free and open-source software under the **GNU GPL v2 or later** (see [LICENSE](LICENSE)). You may use, study, modify and redistribute it under those terms. The plugin links against OBS Studio (GPL-2.0-or-later) and FFmpeg at runtime.


<img width="767" height="634" alt="Captura de tela 2026-11-30 153151" src="https://github.com/user-attachments/assets/e3a7bcfc-6af2-4ab9-953a-60aa49f38806" />

<img width="749" height="628" alt="Captura de tela 2026-11-30 153204" src="https://github.com/user-attachments/assets/aae3f60d-18cb-44af-8178-d8c5bcea1f71" />

<img width="748" height="644" alt="Captura de tela 2026-11-30 153235" src="https://github.com/user-attachments/assets/fbc6d9c8-e045-4b8b-bdc6-be9e6789130e" />

<img width="743" height="639" alt="Captura de tela 2026-11-30 153224" src="https://github.com/user-attachments/assets/5d839b37-3ee7-4fc8-8a50-514dfba3d975" />





