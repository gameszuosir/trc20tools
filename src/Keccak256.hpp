#pragma once

#include <string>
#include <vector>

namespace trc20tools {

class Keccak256 {
public:
    static std::vector<uint8_t> hash(const std::vector<uint8_t>& data);
    static std::string hashHex(const std::vector<uint8_t>& data);
};

} // namespace trc20tools

