# Build script for Windows using Visual Studio

$ErrorActionPreference = "Stop"

Write-Host "MediaOrganizer Build Script" -ForegroundColor Cyan
Write-Host "===========================" -ForegroundColor Cyan
Write-Host ""

# Check if CMake is installed
try {
    $cmakeVersion = cmake --version
    Write-Host "✓ CMake found: $($cmakeVersion[0])" -ForegroundColor Green
} catch {
    Write-Host "✗ CMake not found. Please install CMake from https://cmake.org/" -ForegroundColor Red
    exit 1
}

# Check if Qt6 is installed
if (-not $env:CMAKE_PREFIX_PATH) {
    Write-Host "Warning: CMAKE_PREFIX_PATH not set. Trying to find Qt6..." -ForegroundColor Yellow
    
    # Common Qt installation paths
    $qtPaths = @(
        "C:\Qt\6.*\msvc2026_64",
        "C:\Qt\6.*\msvc2022_64",
        "C:\Qt\6.*\msvc2019_64",
        "$env:USERPROFILE\Qt\6.*\msvc2026_64",
        "$env:USERPROFILE\Qt\6.*\msvc2022_64",
        "$env:USERPROFILE\Qt\6.*\msvc2019_64"
    )
    
    $qtFound = $false
    foreach ($pattern in $qtPaths) {
        $found = Get-Item $pattern -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) {
            $env:CMAKE_PREFIX_PATH = $found.FullName
            Write-Host "✓ Found Qt6 at: $($found.FullName)" -ForegroundColor Green
            $qtFound = $true
            break
        }
    }
    
    if (-not $qtFound) {
        Write-Host "✗ Qt6 not found. Please:" -ForegroundColor Red
        Write-Host "  1. Install Qt6 from https://www.qt.io/download" -ForegroundColor Yellow
        Write-Host "  2. Set CMAKE_PREFIX_PATH environment variable" -ForegroundColor Yellow
        Write-Host "     Example: `$env:CMAKE_PREFIX_PATH='C:\Qt\6.5.0\msvc2026_64'" -ForegroundColor Yellow
        exit 1
    }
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
cmake .. -G "Visual Studio 18 2026"

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ CMake configuration failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

# Build
Write-Host ""
Write-Host "Building project (Release)..." -ForegroundColor Cyan
cmake --build . --config Release

if ($LASTEXITCODE -ne 0) {
    Write-Host "✗ Build failed" -ForegroundColor Red
    Set-Location ..
    exit 1
}

Set-Location ..

Write-Host ""
Write-Host "✓ Build completed successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "Executable location: build\bin\Release\MediaOrganizer.exe" -ForegroundColor Cyan
Write-Host ""
Write-Host "To run the application:" -ForegroundColor Yellow
Write-Host "  .\build\bin\Release\MediaOrganizer.exe" -ForegroundColor White
Write-Host ""

# Ask if user wants to run the application
$runApp = Read-Host "Do you want to run the application now? (Y/N)"
if ($runApp -eq "Y" -or $runApp -eq "y") {
    Write-Host "Starting MediaOrganizer..." -ForegroundColor Cyan
    Start-Process ".\build\bin\Release\MediaOrganizer.exe"
}
