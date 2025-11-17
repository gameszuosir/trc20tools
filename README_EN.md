# TRC20 Address Generator

TRON TRC20 address generator with GPU acceleration. Open source, secure and reliable 🔥

> 📖 [中文文档](README.md) | English Documentation

## ✨ Features

- 🚀 **GPU Acceleration**: High-performance address generation using OpenCL, supporting NVIDIA/AMD/Intel GPUs
- 🔒 **Security Fix**: Fixed the private key brute-force vulnerability in the original profanity program
- 💎 **TRC20 Support**: Generate addresses compliant with TRON network standards
- ⚡ **High Performance**: Fully utilizes GPU parallel computing capabilities (65,536 parallel work items)
- 🎯 **Flexible Matching**: Supports prefix matching, suffix matching, and rule matching
- 📦 **Batch Generation**: Generate multiple addresses at once
- 💾 **File Output**: Automatically saves addresses and private keys to files
- 🔐 **Chain-Compatible**: Integrated with libsecp256k1, generated addresses can be used directly on TRON network

## 🔒 Security Notice

This project fixes the security vulnerability in the original [profanity](https://github.com/johguse/profanity) program. The original program had a private key brute-force issue. For details, refer to:

- [Exploiting the Profanity Flaw](https://medium.com/amber-group/exploiting-the-profanity-flaw-e986576de7ab)
- [1inch Security Advisory](https://blog.1inch.io/a-vulnerability-disclosed-in-profanity-an-ethereum-vanity-address-tool-68ed7455fc8c)

**Important Notes**:
- ✅ Security vulnerability fixed, using system cryptographic secure random number generator
- ✅ Integrated libsecp256k1 to ensure addresses comply with TRON network standards
- ⚠️ It is recommended to use multi-signature addresses after generation for 100% security
- ⚠️ Keep private keys secure and never share them with anyone

## 📋 Build Requirements

### Required Dependencies

- **CMake** version 3.10 or higher
- **C++17 Compiler**
  - Windows: Visual Studio 2019 or higher (MSVC)
  - Linux: GCC 7+ or Clang 5+
  - macOS: Xcode 10+ or Clang 5+

### Optional Dependencies (Recommended)

- **OpenCL SDK** (for GPU acceleration)
  - NVIDIA: [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads)
  - AMD: [AMD APP SDK](https://www.amd.com/en/technologies/amd-app-sdk)
  - Intel: [Intel OpenCL SDK](https://software.intel.com/content/www/us/en/develop/tools/opencl-sdk.html)
- **libsecp256k1** (for chain-compatible address generation)
  - Recommended installation via vcpkg (see instructions below)

## 🔧 Build Instructions

### Windows

#### Method 1: Using vcpkg (Recommended)

1. **Install vcpkg** (if not already installed):
```powershell
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
```

2. **Set environment variable**:
```powershell
$env:VCPKG_ROOT = "C:\vcpkg"
```

3. **Install libsecp256k1**:
```powershell
.\vcpkg\vcpkg.exe install secp256k1:x64-windows
```

4. **Build the project**:
```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

#### Method 2: Without vcpkg (using built-in implementation)

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

**Note**: Without libsecp256k1, generated addresses may not fully comply with TRON network standards.

### Linux

#### Method 1: Using vcpkg (Recommended)

1. **Install vcpkg**:
```bash
git clone https://github.com/Microsoft/vcpkg.git ~/vcpkg
cd ~/vcpkg
./bootstrap-vcpkg.sh
```

2. **Install libsecp256k1**:
```bash
./vcpkg install secp256k1:x64-linux
```

3. **Build the project**:
```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
make -j$(nproc)
```

#### Method 2: Using system package manager

```bash
# Ubuntu/Debian
sudo apt-get install libsecp256k1-dev

# Then build
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### macOS

```bash
# Install dependencies (using Homebrew)
brew install cmake

# Build
mkdir build
cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

## 📦 Build Output

After compilation, the executable will be located at:
- Windows: `build/Release/trc20tools.exe`
- Linux/macOS: `build/trc20tools`

**Important**: The `kernel/vanity.cl` file will be automatically copied to the executable directory to ensure the program can find the OpenCL kernel file.

## 🚀 Usage

### Basic Usage

```bash
# Generate address starting with "T"
./trc20tools -p T

# Generate address starting with "T1"
./trc20tools -p T1

# Generate address starting with "T" and ending with "888888"
./trc20tools -p T -s 888888

# Batch generate 10 addresses
./trc20tools -p T -s 888888 -n 10

# Use rule format (prefix:suffix)
./trc20tools -r T1:888888

# Specify output file
./trc20tools -p T -s 888888 -o my_addresses.txt
```

### Command Line Arguments

| Argument | Long Form | Description | Example |
|----------|-----------|-------------|---------|
| `-p` | `--prefix` | Address prefix | `-p T` |
| `-s` | `--suffix` | Address suffix | `-s 888888` |
| `-r` | `--rule` | Match rule (format: `prefix:suffix`) | `-r T1:888888` |
| `-n` | `--count` | Batch generation count (default: 1) | `-n 10` |
| `-d` | `--device` | GPU device ID (default: 0) | `-d 0` |
| `-t` | `--threads` | GPU thread count (default: auto) | `-t 65536` |
| `-o` | `--output` | Output filename | `-o addresses.txt` |
| `-h` | `--help` | Show help information | `-h` |

### Usage Examples

#### Example 1: Generate Simple Prefix Address

```bash
./trc20tools -p T
```

**Output**:
```
TRC20 Address Generator
======================
Match Rule: T
Batch Count: 1
Device ID: 0
Initializing...
Log file: trc20_addresses_T.txt
Starting address generation...
Press Ctrl+C to stop

Found matching address #1!
Address: TNsn9gwzq5oyVD5Qhveozt4teh1WtTKBUe
Private Key: 9a2cd7769d3d19fff3e9fdfc98987b40c1aed36f18cae04878457c73e391c953
```

#### Example 2: Generate Suffix Address

```bash
./trc20tools -p T -s 888888
```

Generate an address starting with "T" and ending with "888888".

#### Example 3: Batch Generation

```bash
./trc20tools -p T -s 88 -n 10
```

Generate 10 addresses ending with "88" at once.

#### Example 4: Use Rule Format

```bash
./trc20tools -r T1:888888 -n 5
```

Generate 5 addresses starting with "T1" and ending with "888888".

## 📊 Performance

### GPU Mode (Recommended)

- **Parallel Processing**: 65,536 work items running simultaneously
- **Speed**: Tens of thousands to hundreds of thousands of addresses per second (depending on GPU performance)
- **Use Case**: Large batch generation, high-performance requirements

### CPU Mode (Fallback)

- **Single-threaded Processing**
- **Speed**: Approximately 100-1,000 addresses per second (depending on CPU performance)
- **Use Case**: Testing, small batch generation, environments without GPU

The program automatically detects if OpenCL is available:
- ✅ If OpenCL is detected, **GPU mode** is used
- ⚠️ If not detected, automatically falls back to **CPU mode**

## 📁 Output Files

Generated addresses and private keys are automatically saved to files:

- **Default Filename**: `trc20_addresses_<prefix>_<suffix>.txt`
- **Example**: `trc20_addresses_T_888888.txt`
- **Custom Filename**: Use `-o` parameter to specify

**File Format**:
```
========================================
TRC20 Address Generator Results
========================================
Generated addresses and private keys
WARNING: Keep private keys secure!
========================================

[2025-11-16 15:30:45]
Prefix: T
Address: TNsn9gwzq5oyVD5Qhveozt4teh1WtTKBUe
Private Key: 9a2cd7769d3d19fff3e9fdfc98987b40c1aed36f18cae04878457c73e391c953
----------------------------------------
```

## 🔍 Verify Addresses

Generated addresses can be verified on TRON blockchain explorer:

1. Visit [Tronscan](https://tronscan.org/)
2. Enter the generated address in the search box
3. View address information

**Note**:
- Newly generated addresses may show as "Address not found" before first use, which is normal
- Addresses with correct format can be used
- It is recommended to perform a small test transfer to confirm address usability

For detailed verification guide, see: [VERIFY_ON_TRONSCAN.md](VERIFY_ON_TRONSCAN.md)

## 📚 Project Structure

```
trc20tools/
├── src/                    # Source code directory
│   ├── main.cpp           # Main program entry
│   ├── Dispatcher.cpp/hpp # GPU/CPU dispatcher
│   ├── Address.cpp/hpp    # Address generation and validation
│   ├── Base58.cpp/hpp     # Base58 encoding/decoding
│   ├── Keccak256.cpp/hpp  # Keccak256 hash function
│   ├── SHA256.cpp/hpp     # SHA256 hash function
│   ├── Secp256k1.cpp/hpp  # secp256k1 elliptic curve cryptography
│   ├── FileLogger.cpp/hpp # File logging
│   └── MatchRule.cpp/hpp  # Address matching rules
├── kernel/                 # OpenCL kernel files
│   └── vanity.cl          # GPU acceleration kernel
├── CMakeLists.txt         # CMake build configuration
├── README.md              # Project documentation (Chinese)
├── README_EN.md           # Project documentation (English)
├── CUSTOM_ADDRESS_GUIDE.md # Custom address generation guide
└── VERIFY_ON_TRONSCAN.md   # Address verification guide
```

## 🛠️ Troubleshooting

### OpenCL Not Found

**Issue**: Compilation shows "OpenCL not found"

**Solution**:
1. Install the corresponding OpenCL SDK:
   - NVIDIA: Install CUDA Toolkit
   - AMD: Install AMD APP SDK
   - Intel: Install Intel OpenCL SDK
2. Ensure drivers are correctly installed
3. The program will automatically fall back to CPU mode, functionality is not affected

### libsecp256k1 Not Found

**Issue**: Compilation shows "libsecp256k1 not found"

**Solution**:
1. **Recommended**: Install via vcpkg (see build instructions above)
2. Or use system package manager (Linux)
3. The program will use built-in implementation, but generated addresses may not fully comply with standards

### GPU Mode Not Enabled

**Issue**: Runtime shows "CPU mode" instead of "GPU mode"

**Solution**:
1. Check if GPU drivers are installed
2. Check if OpenCL SDK is installed
3. Run `clinfo` (Linux) or OpenCL sample programs to test if OpenCL is available
4. CPU mode is still usable, just slower

## ⚠️ Disclaimer

This tool is for learning and research purposes only. Before using addresses generated by this tool, please ensure:

1. ✅ Security vulnerabilities have been fixed (already fixed)
2. ✅ It is recommended to use multi-signature addresses for improved security
3. ✅ Keep private keys secure and never share them with anyone
4. ✅ Perform small test transfers before using for large amounts
5. ⚠️ Developers are not responsible for any losses resulting from the use of this tool

## 📄 License

This project is modified based on the original profanity project and follows the corresponding open source license.

## 🤝 Contributing

Issues and Pull Requests are welcome!

## 📖 Related Documentation

- [Custom Address Generation Guide](CUSTOM_ADDRESS_GUIDE.md) - Detailed usage instructions and examples
- [TRON Blockchain Explorer Verification Guide](VERIFY_ON_TRONSCAN.md) - How to verify generated addresses

---

**Status**: ✅ Production Ready  
**GPU Acceleration**: ✅ Enabled  
**Chain-Compatible**: ✅ Verified (using libsecp256k1)

