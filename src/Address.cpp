#include "Address.hpp"
#include "Base58.hpp"
#include "Keccak256.hpp"
#include "Secp256k1.hpp"
#include "SHA256.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace trc20tools {

std::vector<uint8_t> Address::keccak256(const std::vector<uint8_t>& data) {
    return Keccak256::hash(data);
}

std::vector<uint8_t> Address::getPublicKey(const std::vector<uint8_t>& privateKey) {
    // 使用 secp256k1 从私钥生成公钥
    return Secp256k1::getPublicKey(privateKey);
}

std::string Address::fromPrivateKey(const std::vector<uint8_t>& privateKey) {
    // TRC20 地址生成流程：
    // 1. 从私钥计算公钥（secp256k1，64字节未压缩格式）
    // 2. 对公钥进行 Keccak256 哈希
    // 3. 取后 20 字节作为地址
    // 4. 添加版本字节（0x41 表示 TRON）
    // 5. 计算双重 SHA256 校验和（取前4字节）
    // 6. Base58 编码
    
    if (privateKey.size() != 32) {
        return "";
    }
    
    // 获取公钥（64字节）
    auto publicKey = getPublicKey(privateKey);
    if (publicKey.empty() || publicKey.size() != 64) {
        return "";
    }
    
    // 对公钥进行 Keccak256 哈希
    auto hash = keccak256(publicKey);
    if (hash.size() != 32) {
        return "";
    }
    
    // 取后 20 字节作为地址
    std::vector<uint8_t> addressBytes(20);
    std::copy(hash.begin() + 12, hash.end(), addressBytes.begin());
    
    // 添加版本字节 0x41 (TRON)
    std::vector<uint8_t> addressWithVersion(21);
    addressWithVersion[0] = 0x41;
    std::copy(addressBytes.begin(), addressBytes.end(), addressWithVersion.begin() + 1);
    
    // 计算双重 SHA256 校验和
    auto sha256_1 = SHA256::hash(addressWithVersion);
    auto sha256_2 = SHA256::hash(sha256_1);
    
    // 添加校验和（前4字节）
    addressWithVersion.insert(addressWithVersion.end(), sha256_2.begin(), sha256_2.begin() + 4);
    
    // Base58 编码
    return Base58::encode(addressWithVersion);
}

std::string Address::fromPrivateKeyHex(const std::string& privateKeyHex) {
    std::vector<uint8_t> privateKey;
    privateKey.reserve(privateKeyHex.length() / 2);
    
    for (size_t i = 0; i < privateKeyHex.length(); i += 2) {
        std::string byteStr = privateKeyHex.substr(i, 2);
        uint8_t byte = static_cast<uint8_t>(std::stoul(byteStr, nullptr, 16));
        privateKey.push_back(byte);
    }
    
    return fromPrivateKey(privateKey);
}

bool Address::matchesPrefix(const std::string& address, const std::string& prefix) {
    if (prefix.empty()) {
        return true;
    }
    
    if (address.length() < prefix.length()) {
        return false;
    }
    
    return address.substr(0, prefix.length()) == prefix;
}

bool Address::matchesSuffix(const std::string& address, const std::string& suffix) {
    if (suffix.empty()) {
        return true;
    }
    
    if (address.length() < suffix.length()) {
        return false;
    }
    
    size_t suffixStart = address.length() - suffix.length();
    return address.substr(suffixStart) == suffix;
}

bool Address::matchesRule(const std::string& address, const std::string& prefix, const std::string& suffix) {
    if (!matchesPrefix(address, prefix)) {
        return false;
    }
    
    if (!matchesSuffix(address, suffix)) {
        return false;
    }
    
    return true;
}

bool Address::isValid(const std::string& address) {
    // TRC20 地址应该：
    // 1. 以 'T' 开头
    // 2. Base58 编码
    // 3. 长度通常为 34 字符
    // 4. 校验和正确
    
    if (address.empty() || address[0] != 'T') {
        return false;
    }
    
    if (address.length() < 26 || address.length() > 34) {
        return false;
    }
    
    // 验证 Base58 字符
    for (char c : address) {
        if (!((c >= '1' && c <= '9') || 
              (c >= 'A' && c <= 'H') || 
              (c >= 'J' && c <= 'N') || 
              (c >= 'P' && c <= 'Z') ||
              (c >= 'a' && c <= 'k') ||
              (c >= 'm' && c <= 'z'))) {
            return false;
        }
    }
    
    // 验证校验和
    auto decoded = Base58::decode(address);
    if (decoded.size() < 25) {  // 21字节地址 + 4字节校验和 = 25字节
        return false;
    }
    
    // 提取地址部分（21字节：1字节版本 + 20字节地址）
    std::vector<uint8_t> addressPart(decoded.begin(), decoded.begin() + 21);
    
    // 提取校验和（最后4字节）
    std::vector<uint8_t> checksumPart(decoded.begin() + 21, decoded.end());
    if (checksumPart.size() < 4) {
        return false;
    }
    
    // 计算双重 SHA256 校验和
    auto sha256_1 = SHA256::hash(addressPart);
    auto sha256_2 = SHA256::hash(sha256_1);
    
    // 验证校验和（前4字节）
    for (size_t i = 0; i < 4; i++) {
        if (checksumPart[i] != sha256_2[i]) {
            return false;
        }
    }
    
    // 验证版本字节（应该是0x41表示TRON）
    if (addressPart[0] != 0x41) {
        return false;
    }
    
    return true;
}

} // namespace trc20tools

