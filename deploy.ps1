# Deploy script - Copy required DLLs to executable directory

$ErrorActionPreference = "Stop"

Write-Host "Deploying MediaOrganizer..." -ForegroundColor Cyan

$qtPath = "C:\Qt\Qt5.7.0\5.7\mingw53_32"
$mingwPath = "C:\Qt\Qt5.7.0\Tools\mingw530_32"
$binPath = ".\build\bin"

# Check if executable exists
if (-not (Test-Path "$binPath\MediaOrganizer.exe")) {
    Write-Host "Error: MediaOrganizer.exe not found. Build the project first." -ForegroundColor Red
    exit 1
}

Write-Host "Copying Qt5 DLLs..." -ForegroundColor Yellow
Copy-Item "$qtPath\bin\Qt5Core.dll" -Destination $binPath -Force
Copy-Item "$qtPath\bin\Qt5Widgets.dll" -Destination $binPath -Force
Copy-Item "$qtPath\bin\Qt5Gui.dll" -Destination $binPath -Force

Write-Host "Copying MinGW runtime DLLs..." -ForegroundColor Yellow
Copy-Item "$mingwPath\bin\libgcc_s_dw2-1.dll" -Destination $binPath -Force
Copy-Item "$mingwPath\bin\libstdc++-6.dll" -Destination $binPath -Force
Copy-Item "$mingwPath\bin\libwinpthread-1.dll" -Destination $binPath -Force

Write-Host "Copying Qt platform plugin..." -ForegroundColor Yellow
New-Item -ItemType Directory -Path "$binPath\platforms" -Force | Out-Null
Copy-Item "$qtPath\plugins\platforms\qwindows.dll" -Destination "$binPath\platforms\" -Force

Write-Host ""
Write-Host "Deployment completed successfully!" -ForegroundColor Green
Write-Host ""
Write-Host "You can now run: .\build\bin\MediaOrganizer.exe" -ForegroundColor Cyan
