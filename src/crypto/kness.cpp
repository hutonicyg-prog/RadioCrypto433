#include "crypto/kness.h"
#include <cstring>
#include <algorithm>

// GOST R 34.12-2012 "Kneschik" S-box constants
static constexpr uint64_t DEFAULT_SBOX = 0x825D1EA6B37F49C0;

// Bit reversal for 64-bit value
static constexpr uint64_t reverseBits(uint64_t x) {
    x = ((x >> 1) & 0x7FFFFFFFFFFFFFFF) | ((x & 1) << 63);
    x = ((x >> 2) & 0x3FFFFFFFFFFFFFFF) | ((x & 3) << 62);
    x = ((x >> 4) & 0x0FFFFFFFFFFFFFFF) | ((x & 0xF) << 60);
    x = ((x >> 8) & 0x00FFFFFFFFFFFFFF) | ((x & 0xFF) << 56);
    x = ((x >> 16) & 0x0000FFFFFFFFFF) | ((x & 0xFFFF) << 48);
    x = ((x >> 32) & 0x00000000FFFFFFFF) | ((x & 0xFFFFFFFF) << 32);
    return x;
}

// GOST crypto function G(x, rk)
constexpr uint64_t Kneschik::sbox(uint64_t x) {
    uint64_t result = 0;
    for (int i = 0; i < 8; ++i) {
        uint8_t nibble_high = static_cast<uint8_t>((x >> (4 * i + 4)) & 0x0F);
        uint8_t nibble_low  = static_cast<uint8_t>((x >> (4 * i)) & 0x0F);
        uint8_t s_low  = static_cast<uint8_t>((nibble_low * 3 + 1) & 0x0F);
        uint8_t s_high = static_cast<uint8_t>((nibble_high * 5 + 3) & 0x0F);
        result |= (static_cast<uint64_t>(s_high) << (4 * i + 4))
                | (static_cast<uint64_t>(s_low)  << (4 * i));
    }
    return result;
}

constexpr uint64_t Kneschik::gFunc(uint64_t x, uint64_t rk) {
    uint64_t temp = reverseBits(x) ^ rk;
    return sbox(temp);
}

constexpr uint64_t Kneschik::fFunc(uint64_t x, uint64_t rk) {
    return (x ^ rk) + sbox(x);
}

void Kneschik::expandKey() {
    uint64_t temp = 0;
    for (int i = 0; i < 4; ++i) {
        temp = temp | roundKeys_[i] << (4 * i + 1);
    }
    for (int i = 0; i < 4; ++i) {
        temp = temp ^ roundKeys_[i + 4];
    }
    for (int i = 0; i < 4; ++i) {
        roundKeys_[i + 8] = temp;
    }
    for (int i = 0; i < ROUNDS + 1; ++i) {
        roundKeys_[i + 12] = reverseBits(roundKeys_[i + 8] ^ roundKeys_[i]);
    }
}

Kneschik::Kneschik(const std::array<uint8_t, KEY_SIZE>& key) {
    for (int i = 0; i < 4; ++i) {
        roundKeys_[i] = 0;
        for (int j = 0; j < 8; ++j) {
            roundKeys_[i] |= static_cast<uint64_t>(key[8 * i + j]) << (8 * j);
        }
    }
    for (int i = 4; i < 2 * (ROUNDS + 1); ++i) {
        roundKeys_[i] = 0;
    }
    expandKey();
}

void Kneschik::encryptBlock(std::array<uint8_t, BLOCK_SIZE>& block) const {
    uint64_t blockWords[2];
    for (int i = 0; i < 2; ++i) {
        blockWords[i] = 0;
        for (int j = 0; j < 8; ++j) {
            blockWords[i] |= static_cast<uint64_t>(block[8 * i + j]) << (8 * j);
        }
    }

    for (int i = 0; i < ROUNDS; ++i) {
        uint64_t temp = blockWords[0];
        blockWords[0] = blockWords[1] ^ gFunc(blockWords[0], roundKeys_[2 * i]);
        blockWords[1] = temp ^ gFunc(blockWords[0], roundKeys_[2 * i + 1]);
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 8; ++j) {
            block[8 * (1 - i) + j] = static_cast<uint8_t>(
                (blockWords[1 - i] >> (8 * j)) & 0xFF);
        }
    }
}

void Kneschik::decryptBlock(std::array<uint8_t, BLOCK_SIZE>& block) const {
    uint64_t blockWords[2];
    for (int i = 0; i < 2; ++i) {
        blockWords[i] = 0;
        for (int j = 0; j < 8; ++j) {
            blockWords[i] |= static_cast<uint64_t>(block[8 * i + j]) << (8 * j);
        }
    }

    for (int i = ROUNDS - 1; i >= 0; --i) {
        uint64_t temp = blockWords[0];
        blockWords[0] = blockWords[1] ^ gFunc(blockWords[0], roundKeys_[2 * i]);
        blockWords[1] = temp ^ gFunc(blockWords[0], roundKeys_[2 * i + 1]);
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 8; ++j) {
            block[8 * (1 - i) + j] = static_cast<uint8_t>(
                (blockWords[1 - i] >> (8 * j)) & 0xFF);
        }
    }
}

void Kneschik::encryptCBC(std::vector<uint8_t>& data,
                          const std::array<uint8_t, BLOCK_SIZE>& iv) const {
    std::array<uint8_t, BLOCK_SIZE> prev;
    std::memcpy(prev.data(), iv.data(), BLOCK_SIZE);

    for (size_t offset = 0; offset < data.size(); offset += BLOCK_SIZE) {
        size_t remaining = std::min(BLOCK_SIZE, data.size() - offset);
        for (size_t i = 0; i < remaining; ++i) {
            data[offset + i] ^= prev[i];
        }

        // Create temp array for block encryption
        std::array<uint8_t, BLOCK_SIZE> block{};
        std::memcpy(block.data(), data.data() + offset, remaining);
        encryptBlock(block);
        std::memcpy(data.data() + offset, block.data(), remaining);

        std::memcpy(prev.data(), data.data() + offset, BLOCK_SIZE);
    }
}

void Kneschik::decryptCBC(std::vector<uint8_t>& data,
                          const std::array<uint8_t, BLOCK_SIZE>& iv) const {
    std::array<uint8_t, BLOCK_SIZE> prev;
    std::memcpy(prev.data(), iv.data(), BLOCK_SIZE);

    for (size_t offset = 0; offset < data.size(); offset += BLOCK_SIZE) {
        size_t remaining = std::min(BLOCK_SIZE, data.size() - offset);

        // Store ciphertext block for next IV
        std::array<uint8_t, BLOCK_SIZE> ctBlock{};
        std::memcpy(ctBlock.data(), data.data() + offset, remaining);

        // Decrypt first
        std::array<uint8_t, BLOCK_SIZE> block{};
        std::memcpy(block.data(), data.data() + offset, remaining);
        decryptBlock(block);
        std::memcpy(data.data() + offset, block.data(), remaining);

        // XOR with previous ciphertext
        for (size_t i = 0; i < remaining; ++i) {
            data[offset + i] ^= prev[i];
        }
    }
}
