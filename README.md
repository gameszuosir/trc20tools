# TRC20 地址生成器

波场（TRON）TRC20 地址生成器，利用 GPU 进行加速。代码开源，安全可靠 🔥

> 📖 [English Documentation](README_EN.md) | 中文文档

## ✨ 功能特性

- 🚀 **GPU 加速**：使用 OpenCL 进行高性能地址生成，支持 NVIDIA/AMD/Intel GPU
- 🔒 **安全修复**：修复了原 profanity 程序的私钥可爆破漏洞
- 💎 **TRC20 支持**：生成符合 TRON 网络标准的地址
- ⚡ **高性能**：充分利用 GPU 并行计算能力（65536 个并行工作项）
- 🎯 **灵活匹配**：支持前缀匹配、后缀匹配、规则匹配
- 📦 **批量生成**：支持一次性生成多个地址
- 💾 **文件输出**：自动保存地址和私钥到文件
- 🔐 **链上兼容**：集成 libsecp256k1，生成的地址可直接在 TRON 网络使用

## 🔒 安全说明

本项目修复了原 [profanity](https://github.com/johguse/profanity) 程序的安全漏洞。原程序存在私钥可爆破的问题，详情可参考：

- [Exploiting the Profanity Flaw](https://medium.com/amber-group/exploiting-the-profanity-flaw-e986576de7ab)
- [1inch 安全公告](https://blog.1inch.io/a-vulnerability-disclosed-in-profanity-an-ethereum-vanity-address-tool-68ed7455fc8c)

**重要提示**：
- ✅ 已修复安全漏洞，使用系统加密安全随机数生成器
- ✅ 集成 libsecp256k1，确保地址符合 TRON 网络标准
- ⚠️ 建议对生成的地址进行多签后再使用，多签后的地址可保证 100% 安全
- ⚠️ **妥善保管私钥，不要泄露给任何人!!!!!!!!!!**

## 📋 编译要求

### 必需依赖

- **CMake** 3.10 或更高版本
- **C++17 编译器**
  - Windows: Visual Studio 2019 或更高版本（MSVC）
  - Linux: GCC 7+ 或 Clang 5+
  - macOS: Xcode 10+ 或 Clang 5+

### 可选依赖（推荐）

- **OpenCL SDK**（用于 GPU 加速）
  - NVIDIA: [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads)
  - AMD: [AMD APP SDK](https://www.amd.com/en/technologies/amd-app-sdk)
  - Intel: [Intel OpenCL SDK](https://software.intel.com/content/www/us/en/develop/tools/opencl-sdk.html)
- **libsecp256k1**（用于链上兼容的地址生成）
  - 推荐通过 vcpkg 安装（见下方说明）

## 🔧 编译步骤

### Windows

#### 方法 1：使用 vcpkg（推荐）

1. **安装 vcpkg**（如果尚未安装）：
```powershell
git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
```

2. **设置环境变量**：
```powershell
$env:VCPKG_ROOT = "C:\vcpkg"
```

3. **安装 libsecp256k1**：
```powershell
.\vcpkg\vcpkg.exe install secp256k1:x64-windows
```

4. **编译项目**：
```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

#### 方法 2：不使用 vcpkg（使用内置实现）

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

**注意**：不使用 libsecp256k1 时，生成的地址可能不完全符合 TRON 网络标准。

### Linux

#### 方法 1：使用 vcpkg（推荐）

1. **安装 vcpkg**：
```bash
git clone https://github.com/Microsoft/vcpkg.git ~/vcpkg
cd ~/vcpkg
./bootstrap-vcpkg.sh
```

2. **安装 libsecp256k1**：
```bash
./vcpkg install secp256k1:x64-linux
```

3. **编译项目**：
```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=~/vcpkg/scripts/buildsystems/vcpkg.cmake
make -j$(nproc)
```

#### 方法 2：使用系统包管理器

```bash
# Ubuntu/Debian
sudo apt-get install libsecp256k1-dev

# 然后编译
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### macOS

```bash
# 安装依赖（使用 Homebrew）
brew install cmake

# 编译
mkdir build
cd build
cmake ..
make -j$(sysctl -n hw.ncpu)
```

## 📦 编译输出

编译完成后，可执行文件位于：
- Windows: `build/Release/trc20tools.exe`
- Linux/macOS: `build/trc20tools`

**重要**：`kernel/vanity.cl` 文件会自动复制到可执行文件目录，确保程序可以找到 OpenCL 内核文件。

## 🚀 使用方法

### 基本用法

```bash
# 生成以 "T" 开头的地址
./trc20tools -p T

# 生成以 "T1" 开头的地址
./trc20tools -p T1

# 生成以 "T" 开头、"888888" 结尾的地址
./trc20tools -p T -s 888888

# 批量生成 10 个地址
./trc20tools -p T -s 888888 -n 10

# 使用规则格式（prefix:suffix）
./trc20tools -r T1:888888

# 指定输出文件
./trc20tools -p T -s 888888 -o my_addresses.txt
```

### 命令行参数

| 参数 | 长参数 | 说明 | 示例 |
|------|--------|------|------|
| `-p` | `--prefix` | 地址前缀 | `-p T` |
| `-s` | `--suffix` | 地址后缀 | `-s 888888` |
| `-r` | `--rule` | 匹配规则（格式：`prefix:suffix`） | `-r T1:888888` |
| `-n` | `--count` | 批量生成数量（默认：1） | `-n 10` |
| `-d` | `--device` | GPU 设备 ID（默认：0） | `-d 0` |
| `-t` | `--threads` | GPU 线程数（默认：自动） | `-t 65536` |
| `-o` | `--output` | 输出文件名 | `-o addresses.txt` |
| `-h` | `--help` | 显示帮助信息 | `-h` |

### 使用示例

#### 示例 1：生成简单前缀地址

```bash
./trc20tools -p T
```

**输出**：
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

#### 示例 2：生成后缀地址

```bash
./trc20tools -p T -s 888888
```

生成以 "T" 开头、"888888" 结尾的地址。

#### 示例 3：批量生成

```bash
./trc20tools -p T -s 88 -n 10
```

一次性生成 10 个以 "88" 结尾的地址。

#### 示例 4：使用规则格式

```bash
./trc20tools -r T1:888888 -n 5
```

生成 5 个以 "T1" 开头、"888888" 结尾的地址。

## 📊 性能说明

### GPU 模式（推荐）

- **并行处理**：65536 个工作项同时运行
- **速度**：数万到数十万地址/秒（取决于 GPU 性能）
- **适用场景**：大批量生成、高性能需求

### CPU 模式（备用）

- **单线程处理**
- **速度**：约 100-1000 地址/秒（取决于 CPU 性能）
- **适用场景**：测试、小批量生成、无 GPU 环境

程序会自动检测 OpenCL 是否可用：
- ✅ 如果检测到 OpenCL，使用 **GPU 模式**
- ⚠️ 如果未检测到，自动回退到 **CPU 模式**

## 📁 输出文件

生成的地址和私钥会自动保存到文件：

- **默认文件名**：`trc20_addresses_<prefix>_<suffix>.txt`
- **示例**：`trc20_addresses_T_888888.txt`
- **自定义文件名**：使用 `-o` 参数指定

**文件格式**：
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

## 🔍 验证地址

生成的地址可以在 TRON 区块链浏览器上验证：

1. 访问 [Tronscan](https://tronscan.org/)
2. 在搜索框中输入生成的地址
3. 查看地址信息

**注意**：
- 新生成的地址在首次使用前可能显示为 "Address not found"，这是正常的
- 地址格式正确即可使用
- 建议进行小额测试转账以确认地址可用性

详细验证指南请参考：[VERIFY_ON_TRONSCAN.md](VERIFY_ON_TRONSCAN.md)

## 📚 项目结构

```
trc20tools/
├── src/                    # 源代码目录
│   ├── main.cpp           # 主程序入口
│   ├── Dispatcher.cpp/hpp # GPU/CPU 调度器
│   ├── Address.cpp/hpp    # 地址生成和验证
│   ├── Base58.cpp/hpp     # Base58 编码/解码
│   ├── Keccak256.cpp/hpp  # Keccak256 哈希函数
│   ├── SHA256.cpp/hpp     # SHA256 哈希函数
│   ├── Secp256k1.cpp/hpp  # secp256k1 椭圆曲线加密
│   ├── FileLogger.cpp/hpp # 文件日志记录
│   └── MatchRule.cpp/hpp  # 地址匹配规则
├── kernel/                 # OpenCL 内核文件
│   └── vanity.cl          # GPU 加速内核
├── CMakeLists.txt         # CMake 构建配置
├── README.md              # 项目说明文档（中文）
├── README_EN.md           # 项目说明文档（英文）
├── CUSTOM_ADDRESS_GUIDE.md # 自定义地址生成指南
└── VERIFY_ON_TRONSCAN.md   # 地址验证指南
```

## 🛠️ 故障排除

### OpenCL 未找到

**问题**：编译时提示 "OpenCL not found"

**解决方案**：
1. 安装相应的 OpenCL SDK：
   - NVIDIA: 安装 CUDA Toolkit
   - AMD: 安装 AMD APP SDK
   - Intel: 安装 Intel OpenCL SDK
2. 确保驱动程序已正确安装
3. 程序会自动回退到 CPU 模式，功能不受影响

### libsecp256k1 未找到

**问题**：编译时提示 "libsecp256k1 not found"

**解决方案**：
1. **推荐**：使用 vcpkg 安装（见上方编译步骤）
2. 或使用系统包管理器安装（Linux）
3. 程序会使用内置实现，但生成的地址可能不完全符合标准

### GPU 模式未启用

**问题**：运行时显示 "CPU mode" 而不是 "GPU mode"

**解决方案**：
1. 检查 GPU 驱动是否已安装
2. 检查 OpenCL SDK 是否已安装
3. 运行 `clinfo`（Linux）或 OpenCL 示例程序测试 OpenCL 是否可用
4. CPU 模式仍可使用，只是速度较慢

## ⚠️ 免责声明

本工具仅供学习和研究使用。使用本工具生成的地址前，请确保：

1. ✅ 已修复安全漏洞（已修复）
2. ✅ 建议使用多签地址以提高安全性
3. ✅ 妥善保管私钥，不要泄露给任何人
4. ✅ 进行小额测试后再用于大额转账
5. ⚠️ 使用本工具产生的任何损失，开发者不承担责任

## 📄 许可证

本项目基于原 profanity 项目修改，遵循相应的开源许可证。

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

## 📖 相关文档

- [自定义地址生成指南](CUSTOM_ADDRESS_GUIDE.md) - 详细的使用说明和示例
- [TRON 区块链浏览器验证指南](VERIFY_ON_TRONSCAN.md) - 如何验证生成的地址

---

**功能状态**: ✅ 生产可用  
**GPU 加速**: ✅ 已启用  
**链上兼容**: ✅ 已验证（使用 libsecp256k1）
