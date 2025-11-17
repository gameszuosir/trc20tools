# PowerShell script to setup libsecp256k1 as Git submodule
# 使用 Git submodule 安装 libsecp256k1 的 PowerShell 脚本

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "libsecp256k1 Setup Script (Submodule)" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# Check if git is available
$gitPath = Get-Command git -ErrorAction SilentlyContinue
if (-not $gitPath) {
    Write-Host "Error: Git is not installed or not in PATH" -ForegroundColor Red
    Write-Host "Please install Git from: https://git-scm.com/download/win" -ForegroundColor Yellow
    exit 1
}

Write-Host "Found Git: $($gitPath.Source)" -ForegroundColor Green
Write-Host ""

# Check if we're in a git repository
$isGitRepo = Test-Path ".git"
if (-not $isGitRepo) {
    Write-Host "Warning: Not in a Git repository. Initializing..." -ForegroundColor Yellow
    git init
}

# Create third_party directory if it doesn't exist
if (-not (Test-Path "third_party")) {
    New-Item -ItemType Directory -Path "third_party" | Out-Null
    Write-Host "Created third_party directory" -ForegroundColor Green
}

# Add submodule
Write-Host "Adding libsecp256k1 as submodule..." -ForegroundColor Cyan
git submodule add https://github.com/bitcoin-core/secp256k1.git third_party/secp256k1

if ($LASTEXITCODE -eq 0) {
    Write-Host "Submodule added successfully!" -ForegroundColor Green
    Write-Host ""
    Write-Host "Note: libsecp256k1 requires autotools to build." -ForegroundColor Yellow
    Write-Host "For Windows, you need:" -ForegroundColor Yellow
    Write-Host "  1. MSYS2 (recommended): https://www.msys2.org/" -ForegroundColor White
    Write-Host "  2. Or use vcpkg instead (see setup_secp256k1_vcpkg.ps1)" -ForegroundColor White
    Write-Host ""
    Write-Host "After building libsecp256k1, reconfigure CMake:" -ForegroundColor Cyan
    Write-Host "  cd build" -ForegroundColor Gray
    Write-Host "  cmake .." -ForegroundColor Gray
    Write-Host "  cmake --build . --config Release" -ForegroundColor Gray
} else {
    Write-Host "Failed to add submodule. Error code: $LASTEXITCODE" -ForegroundColor Red
    exit 1
}

