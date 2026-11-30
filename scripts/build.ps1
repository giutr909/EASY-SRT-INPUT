$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
Set-Location $root

if (-not (Test-Path "deps\lib")) { & "$PSScriptRoot\setup-deps.ps1" }

cmake -S . -B build -G "Visual Studio 18 2026" -A x64
if ($LASTEXITCODE) { throw "CMake configure failed" }
cmake --build build --config Release
if ($LASTEXITCODE) { throw "Build failed" }

$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
		  "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
		  "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw "Inno Setup 6 not found (winget install JRSoftware.InnoSetup)" }
& $iscc "installer\easy-srt-input.iss"
if ($LASTEXITCODE) { throw "Installer build failed" }
Write-Host "Installer: $root\out\easy-srt-input-setup.exe"
