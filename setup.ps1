# setup.ps1 — Run this once to download libraries and build the server
# Requirements: g++ (MinGW) installed and in PATH
# Run with: powershell -ExecutionPolicy Bypass -File setup.ps1

$ErrorActionPreference = "Stop"
Write-Host "=== Restaurant Management System Setup ===" -ForegroundColor Cyan

# Create directories
New-Item -ItemType Directory -Force -Path "backend", "data", "frontend" | Out-Null

Set-Location backend

Write-Host "Downloading cpp-httplib..." -ForegroundColor Yellow
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h" `
    -OutFile "httplib.h" -UseBasicParsing

Write-Host "Downloading nlohmann/json..." -ForegroundColor Yellow
Invoke-WebRequest -Uri "https://raw.githubusercontent.com/nlohmann/json/develop/single_include/nlohmann/json.hpp" `
    -OutFile "json.hpp" -UseBasicParsing

Write-Host "Compiling server..." -ForegroundColor Yellow
g++ -std=c++17 -O2 -o server.exe main.cpp -lstdc++fs 2>&1
if ($LASTEXITCODE -ne 0) {
    Write-Host "Compile failed! Make sure MinGW g++ is installed." -ForegroundColor Red
    exit 1
}

Write-Host "`nBuild successful! Run: ./server.exe" -ForegroundColor Green
Set-Location ..
