<#
.SYNOPSIS
    Creates a complete Windows release package for Blackb0x

.DESCRIPTION
    This script builds Blackb0x and creates a complete release package
    with all dependencies, resources, and documentation ready for distribution.

.PARAMETER Version
    Version string (e.g., "1.0.0")

.PARAMETER OutputDir
    Output directory for the release package

.PARAMETER Clean
    Clean build directory before building

.EXAMPLE
    .\create-release.ps1 -Version "1.0.0" -Clean
#>

param(
    [Parameter(Mandatory=$true)]
    [string]$Version,
    
    [string]$OutputDir = "release",
    
    [switch]$Clean
)

$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$BuildDir = Join-Path $ScriptDir "build"
$InstallDir = Join-Path $ScriptDir "install"
$ReleaseDir = Join-Path $ScriptDir $OutputDir "Blackb0x-$Version-windows-x64"
$ZipPath = Join-Path $ScriptDir $OutputDir "Blackb0x-$Version-windows-x64.zip"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Blackb0x Windows Release Creator" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Version: $Version" -ForegroundColor Yellow
Write-Host "Output: $ReleaseDir" -ForegroundColor Yellow

# Check for vcpkg
if (-not $env:VCPKG_ROOT) {
    Write-Error "VCPKG_ROOT environment variable not set!"
    Write-Host "Please install vcpkg and set VCPKG_ROOT." -ForegroundColor Red
    exit 1
}

$VcpkgToolchain = Join-Path $env:VCPKG_ROOT "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $VcpkgToolchain)) {
    Write-Error "vcpkg toolchain not found at: $VcpkgToolchain"
    exit 1
}

# Clean if requested
if ($Clean -and (Test-Path $BuildDir)) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $BuildDir
}
if ($Clean -and (Test-Path $InstallDir)) {
    Remove-Item -Recurse -Force $InstallDir
}
if (Test-Path $ReleaseDir) {
    Remove-Item -Recurse -Force $ReleaseDir
}
if (Test-Path $ZipPath) {
    Remove-Item -Force $ZipPath
}

# Create directories
New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null
New-Item -ItemType Directory -Path $ReleaseDir -Force | Out-Null

# Configure
Write-Host "Configuring CMake..." -ForegroundColor Yellow
$cmakeArgs = @(
    "-G", "Visual Studio 17 2022",
    "-A", "x64",
    "-DCMAKE_BUILD_TYPE=Release",
    "-DCMAKE_TOOLCHAIN_FILE=$VcpkgToolchain",
    "-DCMAKE_INSTALL_PREFIX=$InstallDir",
    "-B", "build",
    $ScriptDir
)
$exitCode = & cmake @cmakeArgs
if ($exitCode -ne 0) { exit $exitCode }

# Build
Write-Host "Building..." -ForegroundColor Yellow
$buildArgs = @("--build", "build", "--config", "Release", "--parallel")
$exitCode = & cmake @buildArgs
if ($exitCode -ne 0) { exit $exitCode }

# Install
Write-Host "Installing..." -ForegroundColor Yellow
$installArgs = @("--install", "build", "--config", "Release", "--prefix", $InstallDir)
$exitCode = & cmake @installArgs
if ($exitCode -ne 0) { exit $exitCode }

# Copy executable
Write-Host "Packaging release..." -ForegroundColor Yellow
Copy-Item "$BuildDir\src\gui\Release\Blackb0xQt.exe" "$ReleaseDir\Blackb0x.exe"

# Copy Qt plugins
$qtTools = Get-ChildItem "$env:VCPKG_ROOT\installed\x64-windows-tools" -Directory -Filter "qt6*" | Select-Object -First 1
if ($qtTools) {
    $qtPath = $qtTools.FullName
    $pluginsDir = "$ReleaseDir\plugins"
    New-Item -ItemType Directory -Path $pluginsDir -Force | Out-Null
    
    # Platform plugin
    Copy-Item "$qtPath\plugins\platforms\qwindows.dll" "$pluginsDir\" -Force
    
    # Image formats
    $imgFmtDir = "$pluginsDir\imageformats"
    New-Item -ItemType Directory -Path $imgFmtDir -Force | Out-Null
    Copy-Item "$qtPath\plugins\imageformats\qico.dll" "$imgFmtDir\" -Force -ErrorAction SilentlyContinue
    Copy-Item "$qtPath\plugins\imageformats\qsvg.dll" "$imgFmtDir\" -Force -ErrorAction SilentlyContinue
    
    # Styles
    $stylesDir = "$pluginsDir\styles"
    New-Item -ItemType Directory -Path $stylesDir -Force | Out-Null
    Copy-Item "$qtPath\plugins\styles\qwindowsvistastyle.dll" "$stylesDir\" -Force -ErrorAction SilentlyContinue
}

# Copy vcpkg DLLs
$vcpkgBin = "$env:VCPKG_ROOT\installed\x64-windows\bin"
$dlls = @(
    "libusb-1.0.dll", "libcrypto-3.dll", "libssl-3.dll",
    "libplist-2.dll", "libusbmuxd-2.dll", "libimobiledevice-1.dll",
    "libirecovery-1.dll", "libfragmentzip.dll", "libzip.dll",
    "zlib.dll", "libbz2.dll", "liblzma.dll", "libcurl.dll",
    "libssh2.dll", "nghttp2.dll", "zstd.dll"
)

foreach ($dll in $dlls) {
    $src = "$vcpkgBin\$dll"
    if (Test-Path $src) {
        Copy-Item $src "$ReleaseDir\" -Force
    }
}

# Copy resources
$resDir = "$ReleaseDir\resources"
New-Item -ItemType Directory -Path "$resDir\keys" -Force | Out-Null
New-Item -ItemType Directory -Path "$resDir\payloads" -Force | Out-Null
New-Item -ItemType Directory -Path "$resDir\icons" -Force | Out-Null

Copy-Item "$ScriptDir\resources\keys\*" "$resDir\keys\" -Force -ErrorAction SilentlyContinue
Copy-Item "$ScriptDir\resources\payloads\*" "$resDir\payloads\" -Force -ErrorAction SilentlyContinue
Copy-Item "$ScriptDir\resources\icons\*" "$resDir\icons\" -Force -ErrorAction SilentlyContinue

# Copy documentation
Copy-Item "$ScriptDir\README.md" "$ReleaseDir\" -Force

# Create LICENSE
@"
Blackb0x - Apple TV 2/3 Jailbreak Tool
Copyright (C) 2020-2024 NSSpiral

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Original Blackb0x by NSSpiral (spiral)
Qt6 Port by zevrochon-hash

Credits:
- nyan_satan - libbootkit
- dora2ios - iBSS loader for AppleTV3,1
- tihmstar - etasonATV untether
- zzanehip - CBPatcher, iBoot32Patcher, xpwntool updates
- axi0mX - checkm8 exploit
- synackuk - checkm8-A5
- p0sixninja - SHAtter exploit
"@ | Set-Content "$ReleaseDir\LICENSE.txt"

# Create ZIP
Write-Host "Creating ZIP archive..." -ForegroundColor Yellow
Compress-Archive -Path "$ReleaseDir\*" -DestinationPath $ZipPath -Force

Write-Host "========================================" -ForegroundColor Green
Write-Host "Release created successfully!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Green
Write-Host "Package: $ZipPath" -ForegroundColor Cyan
Write-Host "Size: $([math]::Round((Get-Item $ZipPath).Length / 1MB, 2)) MB" -ForegroundColor Cyan
