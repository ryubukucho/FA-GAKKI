# Build FA-gakki (VST3 + Standalone) on Windows and install the VST3
# into the per-user VST3 folder (no admin needed). Cubase scans this path.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

foreach ($t in @("cmake", "git")) {
    if (-not (Get-Command $t -ErrorAction SilentlyContinue)) {
        Write-Host "$t not found. Install CMake and Git first (winget install Kitware.CMake Git.Git)."
        exit 1
    }
}
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    Write-Host "Visual Studio not found. Install VS 2022 (or Build Tools) with the C++ workload."
    exit 1
}

cmake -B build-win -DFETCHCONTENT_UPDATES_DISCONNECTED=ON -G "Visual Studio 17 2022" -A x64
cmake --build build-win --config Release --target FA-gakki_VST3 FA-gakki_Standalone FAGakkiTest
if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED"; exit 1 }

$vst3src = Get-ChildItem -Recurse -Directory -Filter "FA-gakki.vst3" build-win | Select-Object -First 1
$dest = "$env:LOCALAPPDATA\Programs\Common\VST3"
New-Item -ItemType Directory -Force $dest | Out-Null
if (Test-Path "$dest\FA-gakki.vst3") { Remove-Item "$dest\FA-gakki.vst3" -Recurse -Force }
Copy-Item $vst3src.FullName "$dest\FA-gakki.vst3" -Recurse
Write-Host "Installed: $dest\FA-gakki.vst3"

$exe = Get-ChildItem -Recurse -Filter "FA-gakki.exe" build-win | Select-Object -First 1
if ($exe) { Write-Host "Standalone: $($exe.FullName)" }
