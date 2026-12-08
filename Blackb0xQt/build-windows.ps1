<#
.SYNOPSIS
    Build script for Blackb0x Qt on Windows

.DESCRIPTION
    This script builds the Blackb0x Qt application for Windows using vcpkg for dependency management.

.PARAMETER BuildType
    Build configuration (Debug, Release, RelWithDebInfo, MinSizeRel). Default: Release

.PARAMETER Generator
    CMake generator to use. Default: "Visual Studio 17 2022"

.PARAMETER VcpkgRoot
    Path to vcpkg installation. Default: $env:VCPKG_ROOT

.PARAMETER Clean
    Clean build directory before building

.PARAMETER Install
    Install after building

.PARAMETER Package
    Create NSIS installer package

.EXAMPLE
    .\build-windows.ps1 -BuildType Release -Clean -Install -Package
#>

param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$BuildType = "Release",
    
    [string]$Generator = "Visual Studio 17 2022",
    
    [string]$VcpkgRoot = $env:VCPKG_ROOT,
    
    [switch]$Clean,
    
    [switch]$Install,
    
    [switch]$Package
)

# Set error action preference
$ErrorActionPreference = "Stop"

# Get script directory
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$BuildDir = Join-Path $ScriptDir "build"
$InstallDir = Join-Path $ScriptDir "install"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Blackb0x Qt Windows Build Script" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build Type: $BuildType" -ForegroundColor Yellow
Write-Host "Generator: $Generator" -ForegroundColor Yellow
Write-Host "Build Dir: $BuildDir" -ForegroundColor Yellow

# Check for vcpkg
if (-not $VcpkgRoot) {
    Write-Error "VCPKG_ROOT environment variable not set. Please install vcpkg and set VCPKG_ROOT."
    exit 1
}

$VcpkgToolchain = Join-Path $VcpkgRoot "scripts\buildsystems\vcpkg.cmake"
if (-not (Test-Path $VcpkgToolchain)) {
    Write-Error "vcpkg toolchain file not found at: $VcpkgToolchain"
    exit 1
}

Write-Host "Using vcpkg at: $VcpkgRoot" -ForegroundColor Green

# Clean build directory if requested
if ($Clean -and (Test-Path $BuildDir)) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force $BuildDir
}

# Create build directory
if (-not (Test-Path $BuildDir)) {
    New-Item -ItemType Directory -Path $BuildDir | Out-Null
}

# Configure with CMake
Write-Host "Configuring with CMake..." -ForegroundColor Yellow
$CMakeArgs = @(
    "-G", $Generator,
    "-DCMAKE_BUILD_TYPE=$BuildType",
    "-DCMAKE_TOOLCHAIN_FILE=$VcpkgToolchain",
    "-DCMAKE_INSTALL_PREFIX=$InstallDir",
    $ScriptDir
)

$exitCode = & cmake @CMakeArgs
if ($exitCode -ne 0) {
    Write-Error "CMake configuration failed with exit code $exitCode"
    exit $exitCode
}

# Build
Write-Host "Building..." -ForegroundColor Yellow
$BuildArgs = @(
    "--build", $BuildDir,
    "--config", $BuildType,
    "--parallel"
)

$exitCode = & cmake @BuildArgs
if ($exitCode -ne 0) {
    Write-Error "Build failed with exit code $exitCode"
    exit $exitCode
}

# Install if requested
if ($Install) {
    Write-Host "Installing..." -ForegroundColor Yellow
    $InstallArgs = @(
        "--install", $BuildDir,
        "--config", $BuildType,
        "--prefix", $InstallDir
    )
    
    $exitCode = & cmake @InstallArgs
    if ($exitCode -ne 0) {
        Write-Error "Install failed with exit code $exitCode"
        exit $exitCode
    }
    
    Write-Host "Installed to: $InstallDir" -ForegroundColor Green
}

# Package if requested
if ($Package) {
    Write-Host "Creating package..." -ForegroundColor Yellow
    $PackageArgs = @(
        "--build", $BuildDir,
        "--config", $BuildType,
        "--target", "package"
    )
    
    $exitCode = & cmake @PackageArgs
    if ($exitCode -ne 0) {
        Write-Error "Packaging failed with exit code $exitCode"
        exit $exitCode
    }
    
    Write-Host "Package created in: $BuildDir" -ForegroundColor Green
}

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host "========================================" -ForegroundColor Cyan

# Show executable location
$ExePath = Join-Path $BuildDir "src\gui\$BuildType\Blackb0xQt.exe"
if (Test-Path $ExePath) {
    Write-Host "Executable: $ExePath" -ForegroundColor Cyan
}
