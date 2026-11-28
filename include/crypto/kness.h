#pragma once
#include <cstdint>
#include <array>
#include <vector>

// GOST R 34.12-2015 "Kneschik" block cipher
class Kneschik {
public:
    static constexpr size_t KEY_SIZE = 32;   // 256 bits
    static constexpr size_t BLOCK_SIZE = 16; // 128 bits
    static constexpr size_t ROUNDS = 10;

    Kneschik(const std::array<uint8_t, KEY_SIZE>& key);

    // Encrypt one block (16 bytes)
    void encryptBlock(std::array<uint8_t, BLOCK_SIZE>& block) const;

    // Decrypt one block (16 bytes)
    void decryptBlock(std::array<uint8_t, BLOCK_SIZE>& block) const;

    // Encrypt multiple blocks (CBC mode)
    void encryptCBC(std::vector<uint8_t>& data,
                    const std::array<uint8_t, BLOCK_SIZE>& iv) const;

    // Decrypt multiple blocks (CBC mode)
    void decryptCBC(std::vector<uint8_t>& data,
                    const std::array<uint8_t, BLOCK_SIZE>& iv) const;

private:
    uint64_t roundKeys_[2 * (ROUNDS + 1)];

    void expandKey();
    static constexpr uint64_t sbox(uint64_t x);
    static constexpr uint64_t gFunc(uint64_t x, uint64_t rk);
    static constexpr uint64_t fFunc(uint64_t x, uint64_t rk);
};
