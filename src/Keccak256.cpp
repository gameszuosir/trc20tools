#include "Keccak256.hpp"
#include <sstream>
#include <iomanip>
#include <cstring>
#include <array>

namespace trc20tools {

// Keccak256 实现
// 基于 Keccak-f[1600] 算法

static constexpr uint64_t RC[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL,
    0x800000000000808aULL, 0x8000000080008000ULL,
    0x000000000000808bULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008aULL, 0x0000000000000088ULL,
    0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL,
    0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800aULL, 0x800000008000000aULL,
    0x8000000080008081ULL, 0x8000000000008080ULL,
    0x0000000080000001ULL, 0x8000000080008008ULL
};

static inline uint64_t rotl64(uint64_t x, int n) {
    return (x << n) | (x >> (64 - n));
}

static void keccakF1600(uint64_t s[25]) {
    static const int r[5][5] = {
        {0, 36, 3, 41, 18},
        {1, 44, 10, 45, 2},
        {62, 6, 43, 15, 61},
        {28, 55, 25, 21, 56},
        {27, 20, 39, 8, 14}
    };

    for (int round = 0; round < 24; round++) {
        uint64_t C[5], D[5];
        for (int x = 0; x < 5; x++) {
            C[x] = s[x] ^ s[x + 5] ^ s[x + 10] ^ s[x + 15] ^ s[x + 20];
        }
        for (int x = 0; x < 5; x++) {
            D[x] = C[(x + 4) % 5] ^ rotl64(C[(x + 1) % 5], 1);
        }
        for (int y = 0; y < 5; y++) {
            for (int x = 0; x < 5; x++) {
                s[x + 5 * y] ^= D[x];
            }
        }

        uint64_t B[25];
        for (int y = 0; y < 5; y++) {
            for (int x = 0; x < 5; x++) {
                B[y + 5 * ((2 * x + 3 * y) % 5)] = rotl64(s[x + 5 * y], r[x][y]);
            }
        }
        for (int i = 0; i < 25; i++) {
            s[i] = B[i];
        }

        for (int y = 0; y < 5; y++) {
            uint64_t row[5];
            for (int x = 0; x < 5; x++) row[x] = s[x + 5 * y];
            for (int x = 0; x < 5; x++) {
                s[x + 5 * y] = row[x] ^ ((~row[(x + 1) % 5]) & row[(x + 2) % 5]);
            }
        }

        s[0] ^= RC[round];
    }
}

static void keccak(const uint8_t* input, size_t inputLen, uint8_t* output, size_t outputLen, uint8_t delimitedSuffix) {
    uint64_t s[25] = {0};
    const size_t rate = 136;

    // Absorb full blocks
    while (inputLen >= rate) {
        for (size_t i = 0; i < rate; i++) {
            size_t wi = i / 8;
            size_t bi = i % 8;
            s[wi] ^= ((uint64_t)input[i]) << (8 * bi);
        }
        keccakF1600(s);
        input += rate;
        inputLen -= rate;
    }

    // Absorb last block with padding
    uint8_t temp[rate];
    memset(temp, 0, sizeof(temp));
    memcpy(temp, input, inputLen);
    temp[inputLen] = delimitedSuffix;
    temp[rate - 1] |= 0x80;
    for (size_t i = 0; i < rate; i++) {
        size_t wi = i / 8;
        size_t bi = i % 8;
        s[wi] ^= ((uint64_t)temp[i]) << (8 * bi);
    }
    keccakF1600(s);

    // Squeeze
    size_t outIdx = 0;
    while (outIdx < outputLen) {
        size_t toCopy = (outputLen - outIdx < rate) ? (outputLen - outIdx) : rate;
        for (size_t i = 0; i < toCopy; i++) {
            size_t wi = i / 8;
            size_t bi = i % 8;
            output[outIdx + i] = (uint8_t)((s[wi] >> (8 * bi)) & 0xFF);
        }
        outIdx += toCopy;
        if (outIdx < outputLen) keccakF1600(s);
    }
}

std::vector<uint8_t> Keccak256::hash(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> result(32);
    keccak(data.data(), data.size(), result.data(), 32, 0x01);
    return result;
}

std::string Keccak256::hashHex(const std::vector<uint8_t>& data) {
    auto hashBytes = hash(data);
    std::stringstream ss;
    for (uint8_t byte : hashBytes) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }
    return ss.str();
}

} // namespace trc20tools
