#include "Base58.hpp"
#include <algorithm>

namespace trc20tools {

const std::string Base58::ALPHABET = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

std::string Base58::encode(const std::vector<uint8_t>& data) {
    if (data.empty()) {
        return "";
    }
    size_t zeros = 0;
    while (zeros < data.size() && data[zeros] == 0) {
        zeros++;
    }

    // 估算输出大小并准备存放 base58 数字
    std::vector<uint8_t> b58((data.size() - zeros) * 138 / 100 + 1);
    int length = 0;

    for (size_t i = zeros; i < data.size(); ++i) {
        int carry = data[i];
        int j = 0;
        for (int k = (int)b58.size() - 1; (carry != 0 || j < length) && k >= 0; --k, ++j) {
            carry += 256 * b58[k];
            b58[k] = carry % 58;
            carry /= 58;
        }
        length = j;
    }

    auto it = b58.begin() + (b58.size() - length);
    std::string result;
    result.reserve(zeros + length);
    for (size_t i = 0; i < zeros; ++i) {
        result.push_back('1');
    }
    for (; it != b58.end(); ++it) {
        result.push_back(ALPHABET[*it]);
    }
    return result;
}

std::vector<uint8_t> Base58::decode(const std::string& encoded) {
    if (encoded.empty()) {
        return {};
    }

    // 计算前导 '1' 的数量（对应前导零）
    size_t leadingOnes = 0;
    while (leadingOnes < encoded.length() && encoded[leadingOnes] == '1') {
        leadingOnes++;
    }

    // 将Base58字符串转换为大整数
    std::vector<uint8_t> num;
    num.push_back(0); // 初始化为0

    // 处理每个Base58字符
    for (char c : encoded) {
        if (c == '1') {
            // '1' 对应0，需要乘以58
            uint32_t carry = 0;
            for (size_t i = 0; i < num.size(); i++) {
                carry += num[i] * 58;
                num[i] = carry & 0xFF;
                carry >>= 8;
            }
            while (carry > 0) {
                num.push_back(carry & 0xFF);
                carry >>= 8;
            }
        } else {
            size_t pos = ALPHABET.find(c);
            if (pos == std::string::npos) {
                return {}; // 无效字符
            }

            // 将当前数字乘以58并加上新字符的值
            uint32_t carry = static_cast<uint32_t>(pos);
            for (size_t i = 0; i < num.size(); i++) {
                carry += num[i] * 58;
                num[i] = carry & 0xFF;
                carry >>= 8;
            }
            while (carry > 0) {
                num.push_back(carry & 0xFF);
                carry >>= 8;
            }
        }
    }

    // 移除前导零（大端序）
    while (num.size() > 0 && num.back() == 0) {
        num.pop_back();
    }
    
    // 反转为大端序（最高位在前）
    std::reverse(num.begin(), num.end());

    // 添加前导零（对应前导'1'）
    num.insert(num.begin(), leadingOnes, 0);

    return num;
}

} // namespace trc20tools

