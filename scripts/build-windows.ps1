[CmdletBinding()]
param(
    [string]$QtDir = $env:QT_DIR,
    [string]$BuildDir = "build",
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
    [string]$Generator = "Ninja",
    [switch]$SkipPackage
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

function Find-QtDirectory {
    param([string]$Requested)

    if ($Requested) {
        $config = Join-Path $Requested "lib\cmake\Qt6\Qt6Config.cmake"
        if (Test-Path $config) {
            return (Resolve-Path $Requested).Path
        }
        throw "Qt was not found at '$Requested'. Point -QtDir at the kit directory, for example C:\Qt\6.8.3\msvc2022_64."
    }

    if ($env:QT_ROOT_DIR) {
        $config = Join-Path $env:QT_ROOT_DIR "lib\cmake\Qt6\Qt6Config.cmake"
        if (Test-Path $config) {
            return (Resolve-Path $env:QT_ROOT_DIR).Path
        }
    }

    $searchRoots = @("C:\Qt", "$env:USERPROFILE\Qt")
    foreach ($searchRoot in $searchRoots) {
        if (-not (Test-Path $searchRoot)) {
            continue
        }
        $kits = Get-ChildItem -Path $searchRoot -Directory -ErrorAction SilentlyContinue |
            ForEach-Object { Get-ChildItem -Path $_.FullName -Directory -ErrorAction SilentlyContinue } |
            Where-Object { $_.Name -match "msvc|mingw" } |
            Sort-Object FullName -Descending
        foreach ($kit in $kits) {
            if (Test-Path (Join-Path $kit.FullName "lib\cmake\Qt6\Qt6Config.cmake")) {
                return $kit.FullName
            }
        }
    }

    throw "Qt 6 was not found. Install Qt 6.4+ with the Qt Online Installer, then pass -QtDir C:\Qt\6.8.3\msvc2022_64."
}

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake was not found in PATH. Install CMake 3.20 or newer."
}
if ($Generator -eq "Ninja" -and -not (Get-Command ninja -ErrorAction SilentlyContinue)) {
    throw "Ninja was not found in PATH. Install Ninja or pass -Generator 'Visual Studio 17 2022'."
}
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue) -and -not (Get-Command g++.exe -ErrorAction SilentlyContinue)) {
    throw "No C++ compiler was found. Open 'Developer PowerShell for VS 2022' (MSVC) or add MinGW to PATH."
}

$qt = Find-QtDirectory -Requested $QtDir
Write-Host "Using Qt: $qt" -ForegroundColor Cyan

& cmake -S . -B $BuildDir -G $Generator `
    "-DCMAKE_BUILD_TYPE=$Configuration" `
    "-DCMAKE_PREFIX_PATH=$qt" `
    -DBUILD_TESTING=OFF
if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed."
}

& cmake --build $BuildDir --config $Configuration
if ($LASTEXITCODE -ne 0) {
    throw "Build failed."
}

if ($SkipPackage) {
    Write-Host "Build finished. Packaging skipped."
    exit 0
}

$exe = Get-ChildItem -Path $BuildDir -Recurse -Filter "OmniClicker.exe" |
    Where-Object { $_.FullName -notmatch "\\dist\\" } |
    Select-Object -First 1
if (-not $exe) {
    throw "OmniClicker.exe was not produced by the build."
}

$dist = Join-Path (Join-Path $Root $BuildDir) "dist"
if (Test-Path $dist) {
    Remove-Item -Path $dist -Recurse -Force
}
New-Item -ItemType Directory -Path $dist -Force | Out-Null
Copy-Item -Path $exe.FullName -Destination (Join-Path $dist "OmniClicker.exe")

$windeployqt = Join-Path $qt "bin\windeployqt.exe"
if (-not (Test-Path $windeployqt)) {
    throw "windeployqt.exe was not found in '$qt\bin'."
}
& $windeployqt --release --no-translations --no-system-d3d-compiler --no-opengl-sw `
    --compiler-runtime (Join-Path $dist "OmniClicker.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed."
}

Copy-Item -Path "LICENSE" -Destination $dist -Force
Copy-Item -Path "README.md" -Destination $dist -Force
if (Test-Path "README.tr.md") {
    Copy-Item -Path "README.tr.md" -Destination $dist -Force
}

$zip = Join-Path (Join-Path $Root $BuildDir) "OmniClicker-Windows-x64.zip"
if (Test-Path $zip) {
    Remove-Item -Path $zip -Force
}
Compress-Archive -Path (Join-Path $dist "*") -DestinationPath $zip -CompressionLevel Optimal

Write-Host ""
Write-Host "Portable folder: $dist" -ForegroundColor Green
Write-Host "Release zip:     $zip" -ForegroundColor Green
