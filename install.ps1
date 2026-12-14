# install.ps1
Write-Host "Checking for g++..." -ForegroundColor Cyan

if (-not (Get-Command "g++" -ErrorAction SilentlyContinue)) {
    Write-Host "g++ not found. Installing MinGW (WinLibs) via winget..." -ForegroundColor Yellow
    winget install --id=BrechtSanders.WinLibs.POSIX.UCRT -e --accept-package-agreements --accept-source-agreements
    
    $env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
} else {
    Write-Host "g++ is already installed!" -ForegroundColor Green
}

Write-Host "Building the project..." -ForegroundColor Cyan
g++ -std=c++17 out.cpp -o translator.exe

if ($LASTEXITCODE -eq 0) {
    Write-Host "Done! Run ./translator.exe" -ForegroundColor Green
} else {
    Write-Host "Build failed. Try restarting your terminal to apply PATH changes." -ForegroundColor Red
}
