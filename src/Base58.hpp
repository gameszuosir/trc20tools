#pragma once

#include <string>
#include <vector>

namespace trc20tools {

class Base58 {
public:
    static std::string encode(const std::vector<uint8_t>& data);
    static std::vector<uint8_t> decode(const std::string& encoded);

private:
    static const std::string ALPHABET;
};

} // namespace trc20tools

