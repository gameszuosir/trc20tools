#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace trc20tools {

class Address {
public:
    // 从私钥生成 TRC20 地址
    static std::string fromPrivateKey(const std::vector<uint8_t>& privateKey);
    
    // 从私钥十六进制字符串生成地址
    static std::string fromPrivateKeyHex(const std::string& privateKeyHex);
    
    // 检查地址是否匹配前缀
    static bool matchesPrefix(const std::string& address, const std::string& prefix);
    
    // 检查地址是否匹配后缀
    static bool matchesSuffix(const std::string& address, const std::string& suffix);
    
    // 检查地址是否匹配规则（前缀+后缀）
    static bool matchesRule(const std::string& address, const std::string& prefix, const std::string& suffix = "");
    
    // 验证地址格式
    static bool isValid(const std::string& address);

private:
    // Keccak256 哈希
    static std::vector<uint8_t> keccak256(const std::vector<uint8_t>& data);
    
    // 计算公钥（简化版，实际应该使用 secp256k1）
    static std::vector<uint8_t> getPublicKey(const std::vector<uint8_t>& privateKey);
    
    // Base58 编码
    static std::string base58Encode(const std::vector<uint8_t>& data);
};

} // namespace trc20tools

