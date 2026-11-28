#include "crypto/crypto_engine.h"
#include <cstring>

CryptoEngine::CryptoEngine(const std::array<uint8_t, 32>& masterKey)
    : cipher_(masterKey) {}

std::vector<uint8_t> CryptoEngine::encrypt(const std::vector<uint8_t>& plaintext) {
    return cipher_.encrypt(plaintext);
}

std::vector<uint8_t> CryptoEngine::decrypt(const std::vector<uint8_t>& ciphertext) {
    return cipher_.decrypt(ciphertext);
}

const char* CryptoEngine::algorithmName() {
    return RadioCipher::name();
}

const char* CryptoEngine::algorithmVersion() {
    return RadioCipher::version();
}
