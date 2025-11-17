#pragma once

#include <vector>
#include <cstdint>

namespace trc20tools {

class Secp256k1 {
public:
    // 从私钥生成公钥（未压缩，64字节）
    static std::vector<uint8_t> getPublicKey(const std::vector<uint8_t>& privateKey);
    
    // 验证私钥是否有效
    static bool isValidPrivateKey(const std::vector<uint8_t>& privateKey);
    
private:
    // secp256k1 曲线参数
    static constexpr const char* P_HEX = "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F";
    static constexpr const char* N_HEX = "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141";
    static constexpr const char* GX_HEX = "79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798";
    static constexpr const char* GY_HEX = "483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B";
    
    // 大整数运算（简化实现）
    static std::vector<uint8_t> modAdd(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const std::vector<uint8_t>& mod);
    static std::vector<uint8_t> modMul(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b, const std::vector<uint8_t>& mod);
    static std::vector<uint8_t> modPow(const std::vector<uint8_t>& base, const std::vector<uint8_t>& exp, const std::vector<uint8_t>& mod);
    static std::vector<uint8_t> pointMultiply(const std::vector<uint8_t>& scalar, const std::vector<uint8_t>& px, const std::vector<uint8_t>& py);
};

} // namespace trc20tools

