#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include "radio_cipher.h"

// CryptoEngine - обёртка над RadioCipher-433
// Предоставляет простой API для шифрования/дешифрования пакетов

class CryptoEngine {
public:
    static constexpr size_t MAC_SIZE = RadioCipher::MAC_SIZE;

    explicit CryptoEngine(const std::array<uint8_t, 32>& masterKey);

    // Encrypt data with authentication
    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& plaintext);

    // Decrypt data with authentication verification
    std::vector<uint8_t> decrypt(const std::vector<uint8_t>& ciphertext);

    // Get algorithm info
    static const char* algorithmName();
    static const char* algorithmVersion();

private:
    RadioCipher cipher_;
};
