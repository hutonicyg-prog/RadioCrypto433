#include "crypto/chacha20.h"
#include <cstring>
#include <algorithm>

// Initialization constants: "expand 32-byte k"
static uint32_t SIGMA[4] = {
    0x61707865, 0x3320646E, 0x79622D32, 0x6B206574
};

void ChaCha20::quarterRound(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) {
    a += b; d ^= a; d = (d << 16) | (d >> 16);
    c += d; b ^= c; b = (b << 12) | (b >> 20);
    a += b; d ^= a; d = (d << 8)  | (d >> 24);
    c += d; b ^= c; b = (b << 7)  | (b >> 25);
}

ChaCha20::ChaCha20(const std::array<uint8_t, KEY_SIZE>& key,
                   const std::array<uint8_t, NONCE_SIZE>& nonce) {
    // State: constants, key, counter(0), nonce
    state_[0]  = SIGMA[0];
    state_[1]  = SIGMA[1];
    state_[2]  = SIGMA[2];
    state_[3]  = SIGMA[3];

    // Load key (8 x 32-bit words)
    for (int i = 0; i < 8; ++i) {
        state_[4 + i] = static_cast<uint32_t>(key[4 * i])
                      | (static_cast<uint32_t>(key[4 * i + 1]) << 8)
                      | (static_cast<uint32_t>(key[4 * i + 2]) << 16)
                      | (static_cast<uint32_t>(key[4 * i + 3]) << 24);
    }

    // Block counter = 0
    state_[12] = 0;

    // Nonce (3 x 32-bit words)
    state_[13] = static_cast<uint32_t>(nonce[0])
               | (static_cast<uint32_t>(nonce[1]) << 8)
               | (static_cast<uint32_t>(nonce[2]) << 16)
               | (static_cast<uint32_t>(nonce[3]) << 24);
    state_[14] = static_cast<uint32_t>(nonce[4])
               | (static_cast<uint32_t>(nonce[5]) << 8)
               | (static_cast<uint32_t>(nonce[6]) << 16)
               | (static_cast<uint32_t>(nonce[7]) << 24);
    state_[15] = static_cast<uint32_t>(nonce[8])
               | (static_cast<uint32_t>(nonce[9]) << 8)
               | (static_cast<uint32_t>(nonce[10]) << 16)
               | (static_cast<uint32_t>(nonce[11]) << 24);
}

void ChaCha20::chacha20Block(uint32_t* output) {
    uint32_t working[16];
    std::memcpy(working, state_, sizeof(state_));

    // 20 rounds (10 iterations of column + diagonal double rounds)
    for (int i = 0; i < 10; ++i) {
        // Column rounds
        quarterRound(working[0],  working[4],  working[8],  working[12]);
        quarterRound(working[1],  working[5],  working[9],  working[13]);
        quarterRound(working[2],  working[6],  working[10], working[14]);
        quarterRound(working[3],  working[7],  working[11], working[15]);
        // Diagonal rounds
        quarterRound(working[0],  working[5],  working[10], working[15]);
        quarterRound(working[1],  working[6],  working[11], working[12]);
        quarterRound(working[2],  working[7],  working[8],  working[13]);
        quarterRound(working[3],  working[4],  working[9],  working[14]);
    }

    // Add original state to working state
    for (int i = 0; i < 16; ++i) {
        output[i] = working[i] + state_[i];
    }

    // Increment block counter
    state_[12]++;
}

void ChaCha20::crypt(std::vector<uint8_t>& data) {
    std::array<uint32_t, BLOCK_SIZE / sizeof(uint32_t)> blockWords;

    for (size_t offset = 0; offset < data.size(); ) {
        chacha20Block(blockWords.data());

        size_t remaining = std::min(BLOCK_SIZE, data.size() - offset);
        for (size_t i = 0; i < remaining; ++i) {
            data[offset + i] ^= reinterpret_cast<uint8_t*>(blockWords.data())[i];
        }

        // Undo the counter increment from chacha20Block
        state_[12]--;

        // Advance offset
        offset += remaining;
    }
}
