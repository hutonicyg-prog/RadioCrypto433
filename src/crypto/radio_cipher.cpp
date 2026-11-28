#include "crypto/radio_cipher.h"
#include <cstring>
#include <algorithm>

// RadioCipher-433: Гибридный алгоритм шифрования
// Комбинирует ГОСТ Кузнечик (блочный) + ChaCha20 (поточный)

std::array<uint8_t, RadioCipher::KEY_SIZE> RadioCipher::deriveKey(
    const char* label, uint32_t counter) {
    std::array<uint8_t, KEY_SIZE> result{};

    // Pass 1: ChaCha20-based derivation
    std::array<uint8_t, KEY_SIZE> chachaOut{};
    std::array<uint8_t, NONCE_SIZE> chachaNonce{};

    uint64_t hashVal = 0;
    for (size_t i = 0; i < std::strlen(label); ++i) {
        hashVal = hashVal * 31 + label[i];
    }
    hashVal = hashVal * 31 + counter;
    for (size_t i = 0; i < NONCE_SIZE; ++i) {
        chachaNonce[i] = static_cast<uint8_t>((hashVal >> (8 * i)) & 0xFF);
    }

    ChaCha20 chachaDerive(chachaKey_, chachaNonce);
    std::vector<uint8_t> chachaOutVec(chachaOut.begin(), chachaOut.end());
    chachaDerive.crypt(chachaOutVec);
    for (size_t i = 0; i < KEY_SIZE; ++i) {
        chachaOut[i] = chachaOutVec[i];
    }

    // Pass 2: Kneschik-based derivation
    std::array<uint8_t, Kneschik::BLOCK_SIZE> knessBlock{};
    size_t copyLen = std::min(std::strlen(label), Kneschik::BLOCK_SIZE);
    std::memcpy(knessBlock.data(), label, copyLen);
    for (size_t i = 0; i < 4 && i + copyLen < Kneschik::BLOCK_SIZE; ++i) {
        knessBlock[copyLen + i] = static_cast<uint8_t>((counter >> (8 * i)) & 0xFF);
    }
    // Zero-pad
    std::fill(knessBlock.begin() + copyLen + 4, knessBlock.end(), 0);

    Kneschik knessDerive(macKey_);
    knessDerive.encryptBlock(knessBlock);

    for (size_t i = 0; i < KEY_SIZE; ++i) {
        result[i] = chachaOut[i] ^ knessBlock[i % Kneschik::BLOCK_SIZE];
    }

    return result;
}

RadioCipher::RadioCipher(const std::array<uint8_t, KEY_SIZE>& masterKey)
    : masterKey_(), knessKey_(), chachaKey_(), macKey_() {
    std::memcpy(masterKey_.data(), masterKey.data(), KEY_SIZE);
    deriveSubKeys(masterKey);
}

void RadioCipher::deriveSubKeys(const std::array<uint8_t, KEY_SIZE>& masterKey) {
    std::memcpy(masterKey_.data(), masterKey.data(), KEY_SIZE);
    knessKey_ = deriveKey("kneschik-subkey", 0);
    chachaKey_ = deriveKey("chacha20-subkey", 1);
    macKey_ = deriveKey("mac-subkey", 2);

    kness_ = std::make_unique<Kneschik>(knessKey_);
    std::array<uint8_t, NONCE_SIZE> zeroNonce{};
    chacha_ = std::make_unique<ChaCha20>(chachaKey_, zeroNonce);
}

std::array<uint8_t, RadioCipher::MAC_SIZE> RadioCipher::computeMAC(
    const std::vector<uint8_t>& data) {
    std::array<uint8_t, MAC_SIZE> mac{};

    // ChaCha20-based MAC
    std::array<uint8_t, NONCE_SIZE> chachaNonce{};
    if (data.size() >= NONCE_SIZE) {
        std::memcpy(chachaNonce.data(), data.data(), NONCE_SIZE);
    }

    ChaCha20 chachaMAC(macKey_, chachaNonce);
    std::vector<uint8_t> temp(data);
    chachaMAC.crypt(temp);

    std::array<uint8_t, 16> chachaMACTag{};
    if (temp.size() >= 16) {
        std::memcpy(chachaMACTag.data(),
                    temp.data() + temp.size() - 16, 16);
    }

    // Kneschik-based MAC
    std::array<uint8_t, Kneschik::BLOCK_SIZE> macBlock{};
    size_t offset = 0;
    for (size_t i = 0; i < Kneschik::BLOCK_SIZE && offset < data.size(); ++i, ++offset) {
        macBlock[i] = data[offset];
    }
    Kneschik knessMAC(macKey_);
    knessMAC.encryptBlock(macBlock);

    while (offset + Kneschik::BLOCK_SIZE <= data.size()) {
        std::array<uint8_t, Kneschik::BLOCK_SIZE> block{};
        for (size_t j = 0; j < Kneschik::BLOCK_SIZE; ++j, ++offset) {
            block[j] = data[offset];
        }
        for (size_t j = 0; j < Kneschik::BLOCK_SIZE; ++j) {
            block[j] ^= macBlock[j];
        }
        knessMAC.encryptBlock(block);
        std::memcpy(macBlock.data(), block.data(), Kneschik::BLOCK_SIZE);
    }
    if (offset < data.size()) {
        for (size_t i = 0; i < data.size() - offset; ++i) {
            macBlock[i] ^= data[offset + i];
        }
        knessMAC.encryptBlock(macBlock);
    }

    std::memcpy(mac.data(), chachaMACTag.data(), 16);
    std::memcpy(mac.data() + 16, macBlock.data(), 16);

    return mac;
}

bool RadioCipher::verifyMAC(const std::vector<uint8_t>& data,
                            const std::array<uint8_t, MAC_SIZE>& expectedMAC) {
    auto actualMAC = computeMAC(data);
    uint8_t result = 0;
    for (size_t i = 0; i < MAC_SIZE; ++i) {
        result |= actualMAC[i] ^ expectedMAC[i];
    }
    return result == 0;
}

std::vector<uint8_t> RadioCipher::encrypt(const std::vector<uint8_t>& plaintext) {
    // Step 1: Kneschik CBC
    std::array<uint8_t, Kneschik::BLOCK_SIZE> knessIV{};
    uint32_t seed = static_cast<uint32_t>(
        reinterpret_cast<uintptr_t>(this) ^
        reinterpret_cast<uintptr_t>(&knessIV));
    for (auto& b : knessIV) {
        seed = seed * 1103515245 + 12345;
        b = static_cast<uint8_t>((seed >> 16) & 0xFF);
    }

    std::vector<uint8_t> knessCiphertext(plaintext);
    size_t paddedSize = ((knessCiphertext.size() + Kneschik::BLOCK_SIZE - 1) /
                         Kneschik::BLOCK_SIZE) * Kneschik::BLOCK_SIZE;
    if (knessCiphertext.size() < paddedSize) {
        knessCiphertext.resize(paddedSize, 0);
    }
    kness_->encryptCBC(knessCiphertext, knessIV);

    // Step 2: ChaCha20
    std::array<uint8_t, NONCE_SIZE> chachaNonce{};
    seed = static_cast<uint32_t>(
        reinterpret_cast<uintptr_t>(&chachaNonce));
    for (auto& b : chachaNonce) {
        seed = seed * 1103515245 + 12345;
        b = static_cast<uint8_t>((seed >> 16) & 0xFF);
    }

    ChaCha20 chachaCipher(chachaKey_, chachaNonce);
    chachaCipher.crypt(knessCiphertext);

    // Build output: [nonce:12] [IV:16] [ciphertext] [mac:32]
    std::vector<uint8_t> output;
    output.reserve(NONCE_SIZE + Kneschik::BLOCK_SIZE +
                   knessCiphertext.size() + MAC_SIZE);
    output.insert(output.end(), chachaNonce.begin(), chachaNonce.end());
    output.insert(output.end(), knessIV.begin(), knessIV.end());
    output.insert(output.end(), knessCiphertext.begin(), knessCiphertext.end());

    auto mac = computeMAC(output);
    output.insert(output.end(), mac.begin(), mac.end());

    return output;
}

std::vector<uint8_t> RadioCipher::decrypt(const std::vector<uint8_t>& ciphertext) {
    if (ciphertext.size() < NONCE_SIZE + Kneschik::BLOCK_SIZE +
        Kneschik::BLOCK_SIZE + MAC_SIZE) {
        throw std::runtime_error("RadioCipher-433: ciphertext too short");
    }

    std::array<uint8_t, NONCE_SIZE> chachaNonce;
    std::array<uint8_t, Kneschik::BLOCK_SIZE> knessIV;
    std::array<uint8_t, MAC_SIZE> expectedMAC;

    std::memcpy(chachaNonce.data(), ciphertext.data(), NONCE_SIZE);
    std::memcpy(knessIV.data(), ciphertext.data() + NONCE_SIZE, Kneschik::BLOCK_SIZE);
    std::memcpy(expectedMAC.data(),
                ciphertext.data() + ciphertext.size() - MAC_SIZE, MAC_SIZE);

    if (!verifyMAC(std::vector<uint8_t>(ciphertext.begin(),
                                        ciphertext.end() - MAC_SIZE),
                   expectedMAC)) {
        throw std::runtime_error("RadioCipher-433: MAC verification failed!");
    }

    std::vector<uint8_t> encrypted(
        ciphertext.begin() + NONCE_SIZE + Kneschik::BLOCK_SIZE,
        ciphertext.end() - MAC_SIZE);

    ChaCha20 chachaCipher(chachaKey_, chachaNonce);
    chachaCipher.crypt(encrypted);

    kness_->decryptCBC(encrypted, knessIV);

    while (!encrypted.empty() && encrypted.back() == 0) {
        encrypted.pop_back();
    }

    return encrypted;
}
