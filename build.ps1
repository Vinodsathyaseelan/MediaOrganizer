# Build script for Windows using MinGW

$ErrorActionPreference = "Stop"

Write-Host "MediaOrganizer Build Script" -ForegroundColor Cyan
Write-Host "===========================" -ForegroundColor Cyan
Write-Host ""

# Set Qt5 path
$env:CMAKE_PREFIX_PATH = "C:\Qt\Qt5.7.0\5.7\mingw53_32"
$env:PATH = "C:\Qt\Qt5.7.0\5.7\mingw53_32\bin;C:\Qt\Qt5.7.0\Tools\mingw530_32\bin;$env:PATH"

# Check if CMake is installed
try {
    $cmakeVersion = cmake --version
    Write-Host "CMake found: $($cmakeVersion[0])" -ForegroundColor Green
} catch {
    Write-Host "CMake not found. Please install CMake from https://cmake.org/" -ForegroundColor Red
    exit 1
}

# Check if MinGW is available
try {
    $mingwVersion = g++ --version
    Write-Host "MinGW found: $($mingwVersion[0])" -ForegroundColor Green
} catch {
    Write-Host "MinGW not found in PATH" -ForegroundColor Red
    exit 1
}

Write-Host ""
Write-Host "Building MediaOrganizer..." -ForegroundColor Cyan
Write-Host ""

# Create build directory
if (Test-Path "build") {
    Write-Host "Cleaning previous build..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force build
}

New-Item -ItemType Directory -Path build | Out-Null
Set-Location build

# Configure with CMake
Write-Host "Configuring project..." -ForegroundColor Cyan
cmake .. -G "MinGW Makefiles"

if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configuration failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

# Build
Write-Host ""
Write-Host "Building project (Release)..." -ForegroundColor Cyan
cmake --build .

if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Set-Location ..

Write-Host ""
Write-Host "Build completed successfully!" -ForegroundColor Green
Write-Host ""

# Auto-deploy DLLs
Write-Host "Deploying application..." -ForegroundColor Cyan
& ".\deploy.ps1"

Write-Host ""
Write-Host "Executable location: build\bin\MediaOrganizer.exe" -ForegroundColor Cyan
