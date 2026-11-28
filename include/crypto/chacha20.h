#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include <stdexcept>

// ChaCha20 stream cipher (RFC 8439)
class ChaCha20 {
public:
    static constexpr size_t KEY_SIZE = 32;
    static constexpr size_t NONCE_SIZE = 12;
    static constexpr size_t BLOCK_SIZE = 64;

    ChaCha20(const std::array<uint8_t, KEY_SIZE>& key,
             const std::array<uint8_t, NONCE_SIZE>& nonce);

    // Encrypt/decrypt (XOR stream cipher - same function)
    void crypt(std::vector<uint8_t>& data);

private:
    uint32_t state_[16];

    static void quarterRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d);
    void chacha20Block(uint32_t* output);
};
