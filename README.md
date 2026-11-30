# OBS Input SRT

OBS Studio source plugin that receives **SRT** streams in **Caller**, **Listener** or **Rendezvous** mode. Decoding uses the FFmpeg (with libsrt) already bundled with OBS Studio, so no extra libraries are shipped.

Requires **OBS Studio 33+ on Windows x64**.

## Source: "SRT Input"

The properties dialog is dynamic: fields change with **SRT Type**.

| Field | Caller | Listener | Rendezvous |
|---|---|---|---|
| Host Name | yes | – | yes |
| IPv6 checkbox | – | yes | – |
| Latency (ms) | yes | yes | yes |
| Port | yes | yes | yes |
| Decoder Delay (ms) | yes | yes | yes |
| Stream ID | yes | yes | yes |
| Passphrase (10–64 chars) | yes | yes | yes |
| Key Length (32 / 24 / 16) | yes | yes | yes |
| Audio Track (All, Track 1–8) | yes | yes | yes |

Notes: "All" mixes every audio stream of the incoming MPEG-TS; "Track N" selects the Nth audio stream. Decoder Delay buffers packets before decoding. The source reconnects automatically.

## Install

Run `obs-input-srt-setup.exe` (administrator). It installs to `%ProgramData%\obs-studio\plugins\obs-input-srt`. Close OBS first. Uninstall from Windows "Apps".

## Build

Requirements: Visual Studio (C++), CMake, git, [Inno Setup 6](https://jrsoftware.org/isinfo.php), and OBS Studio 33 installed.

```powershell
.\scripts\build.ps1
```

This fetches the libobs/FFmpeg headers and generates import libraries from the installed OBS (`scripts\setup-deps.ps1`), builds the DLL, and produces `out\obs-input-srt-setup.exe`.

## Layout

```
src/         plugin sources
data/locale/ en-US and pt-BR strings
resources/   Windows version resource
installer/   Inno Setup script
scripts/     dependency setup and build
```

## License

GPL-2.0, see `LICENSE`.

---

**PT-BR:** Plugin de fonte para OBS Studio que recebe SRT (Caller, Listener, Rendezvous) com campos dinâmicos conforme o tipo. Instale com `obs-input-srt-setup.exe` (OBS 33+).
