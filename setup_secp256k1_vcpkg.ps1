# PowerShell script to setup libsecp256k1 using vcpkg
# 使用 vcpkg 安装 libsecp256k1 的 PowerShell 脚本

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "libsecp256k1 Setup Script (vcpkg)" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check if vcpkg exists
$vcpkgPath = $env:VCPKG_ROOT
if (-not $vcpkgPath) {
    Write-Host "VCPKG_ROOT environment variable not set." -ForegroundColor Yellow
    Write-Host ""
    Write-Host "Please install vcpkg first:" -ForegroundColor Yellow
    Write-Host "  1. git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg" -ForegroundColor White
    Write-Host "  2. cd C:\vcpkg" -ForegroundColor White
    Write-Host "  3. .\bootstrap-vcpkg.bat" -ForegroundColor White
    Write-Host "  4. Set environment variable: VCPKG_ROOT=C:\vcpkg" -ForegroundColor White
    Write-Host ""
    Write-Host "Or specify vcpkg path manually:" -ForegroundColor Yellow
    $vcpkgPath = Read-Host "Enter vcpkg path (e.g., C:\vcpkg)"
}

if (-not (Test-Path "$vcpkgPath\vcpkg.exe")) {
    Write-Host "Error: vcpkg.exe not found at $vcpkgPath" -ForegroundColor Red
    exit 1
}

Write-Host "Found vcpkg at: $vcpkgPath" -ForegroundColor Green
Write-Host ""

# Install secp256k1
Write-Host "Installing secp256k1:x64-windows..." -ForegroundColor Cyan
& "$vcpkgPath\vcpkg.exe" install secp256k1:x64-windows

if ($LASTEXITCODE -eq 0) {
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Green
    Write-Host "Installation completed successfully!" -ForegroundColor Green
    Write-Host "========================================" -ForegroundColor Green
    Write-Host ""
    Write-Host "Next steps:" -ForegroundColor Cyan
    Write-Host "  1. Reconfigure CMake:" -ForegroundColor White
    Write-Host "     cd build" -ForegroundColor Gray
    Write-Host "     cmake .." -ForegroundColor Gray
    Write-Host "  2. Rebuild the project:" -ForegroundColor White
    Write-Host "     cmake --build . --config Release" -ForegroundColor Gray
    Write-Host ""
} else {
    Write-Host ""
    Write-Host "Installation failed. Please check the error messages above." -ForegroundColor Red
    exit 1
}

