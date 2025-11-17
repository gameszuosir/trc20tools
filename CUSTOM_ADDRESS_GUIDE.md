# 🎯 自定义地址生成指南

## ✅ 功能确认

**当前项目已经完全支持自定义地址生成！**

### 支持的功能

1. ✅ **自定义后缀地址**（如 888888）
2. ✅ **自定义前缀地址**（如 T1, T12）
3. ✅ **GPU 加速计算**
4. ✅ **上链可用地址**（使用 libsecp256k1）

## 🚀 使用方法

### 基本用法

#### 1. 生成以特定后缀结尾的地址

```bash
# 生成以 888888 结尾的地址
.\trc20tools.exe -p T -s 888888

# 生成以 555555 结尾的地址
.\trc20tools.exe -p T -s 555555

# 生成多个地址
.\trc20tools.exe -p T -s 888888 -n 10
```

#### 2. 使用规则格式

```bash
# 格式：prefix:suffix
.\trc20tools.exe -r T:888888

# 生成以 T1 开头，888888 结尾的地址
.\trc20tools.exe -r T1:888888
```

#### 3. 自定义前缀

```bash
# 生成以 T1 开头的地址
.\trc20tools.exe -p T1

# 生成以 T12 开头的地址
.\trc20tools.exe -p T12
```

### 完整参数说明

```bash
.\trc20tools.exe [选项]

选项：
  -p, --prefix <prefix>    地址前缀（如 T, T1, T12）
  -s, --suffix <suffix>    地址后缀（如 888888, 555555）
  -r, --rule <rule>        匹配规则（格式：prefix:suffix）
  -n, --count <num>        批量生成数量（默认：1）
  -d, --device <ID>        GPU 设备 ID（默认：0）
  -t, --threads <num>      GPU 线程数（默认：自动）
  -o, --output <file>      输出文件名
  -h, --help               显示帮助信息
```

## ⚡ GPU 加速

### 自动检测

程序会自动检测并使用 GPU：
- ✅ 如果检测到 OpenCL，使用 **GPU 模式**
- ⚠️ 如果未检测到，使用 **CPU 模式**

### GPU 模式提示

运行时看到以下信息表示 GPU 加速已启用：
```
OpenCL config => global: 65536, local: 256
GPU mode: Generating addresses...
```

### 检查 GPU 状态

```bash
# 运行程序时会显示 GPU 信息
.\trc20tools.exe -p T -s 88
```

如果看到：
- `GPU mode: Generating addresses...` → ✅ GPU 加速已启用
- `CPU mode: Generating addresses...` → ⚠️ 使用 CPU（较慢）

## 📊 生成时间估算

### 后缀长度与生成时间

| 后缀长度 | 概率 | 预估时间（GPU） | 预估时间（CPU） |
|---------|------|---------------|----------------|
| 1 位 | 1/58 | < 1 秒 | < 1 秒 |
| 2 位 | 1/3,364 | < 1 秒 | 几秒 |
| 3 位 | 1/195,112 | 几秒 | 几分钟 |
| 4 位 | 1/11,316,496 | 几分钟 | 几十分钟 |
| 5 位 | 1/656,356,768 | 几十分钟 | 几小时 |
| 6 位（如 888888） | 1/38,068,692,544 | 几小时 | 几天 |

**注意**：实际时间取决于：
- GPU 性能（GPU 模式）
- CPU 性能（CPU 模式）
- 运气（随机性）

### 推荐设置

- **快速测试**：使用 1-3 位后缀
- **实用地址**：使用 4-5 位后缀
- **特殊地址**：使用 6 位及以上后缀（需要耐心）

## 💡 使用示例

### 示例 1：生成以 888888 结尾的地址

```bash
.\trc20tools.exe -p T -s 888888 -n 1
```

**输出**：
```
TRC20 Address Generator
======================
Match Rule: T (suffix: 888888)
Batch Count: 1
GPU mode: Generating addresses...

Found matching address #1 after XXXXX attempts: TXXXXXXXXXXXXX888888
Address: TXXXXXXXXXXXXX888888
Private Key: xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
```

### 示例 2：批量生成多个地址

```bash
.\trc20tools.exe -p T -s 88 -n 10
```

生成 10 个以 88 结尾的地址。

### 示例 3：指定输出文件

```bash
.\trc20tools.exe -p T -s 888888 -o my_addresses.txt
```

### 示例 4：使用规则格式

```bash
.\trc20tools.exe -r T1:888888 -n 5
```

生成 5 个以 T1 开头、888888 结尾的地址。

## 🔒 安全性确认

### ✅ 上链可用

- ✅ 使用 **libsecp256k1** 库生成地址
- ✅ 地址符合 TRON 网络标准
- ✅ 可以在 TRON 区块链浏览器验证
- ✅ 可以接收和发送 TRX/USDT-TRC20

### ✅ 私钥安全

- ✅ 完全本地生成
- ✅ 不经过网络传输
- ✅ 使用系统加密安全随机数生成器
- ✅ 私钥保存在本地文件

## 📝 输出文件

生成的地址和私钥会保存到文件：
- 默认文件名：`trc20_addresses_<prefix>_<suffix>.txt`
- 例如：`trc20_addresses_T_888888.txt`

文件格式：
```
========================================
TRC20 Address Generator Results
========================================
[2025-11-16 12:00:00]
Prefix: T
Address: TXXXXXXXXXXXXX888888
Private Key: xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
----------------------------------------
```

## ⚠️ 注意事项

1. **生成时间**
   - 后缀越长，生成时间越长
   - 6 位后缀（如 888888）可能需要几小时
   - 建议在后台运行或使用 `nohup`（Linux）

2. **GPU 要求**
   - 需要支持 OpenCL 的 GPU（NVIDIA/AMD/Intel）
   - 已安装相应的驱动和 SDK

3. **资源占用**
   - GPU 模式会占用 GPU 资源
   - CPU 模式会占用 CPU 资源
   - 生成过程中可能影响其他应用性能

4. **私钥安全**
   - ⚠️ 妥善保管生成的私钥
   - ⚠️ 不要分享私钥给任何人
   - ⚠️ 建议使用加密存储

## 🎯 快速开始

### 测试功能（快速）

```bash
# 生成以 8 结尾的地址（快速）
.\trc20tools.exe -p T -s 8
```

### 生成实用地址

```bash
# 生成以 8888 结尾的地址（中等时间）
.\trc20tools.exe -p T -s 8888 -n 5
```

### 生成特殊地址

```bash
# 生成以 888888 结尾的地址（需要耐心）
.\trc20tools.exe -p T -s 888888 -n 1
```

## 📚 相关文档

- `README.md` - 项目说明
- `SECURITY_PRIVATE_KEY.md` - 私钥安全说明
- `VERIFY_ON_TRONSCAN.md` - TRON 区块链浏览器验证指南
- `INTEGRATION_COMPLETE.md` - libsecp256k1 集成说明

---

**功能状态**: ✅ 完全支持
**GPU 加速**: ✅ 已启用
**上链可用**: ✅ 已验证
