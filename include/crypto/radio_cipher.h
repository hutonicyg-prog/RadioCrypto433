#pragma once
#include <cstdint>
#include <array>
#include <vector>
#include <memory>
#include "chacha20.h"
#include "kness.h"

// ============================================================
// RadioCipher-433: Гибридный алгоритм шифрования
// Комбинирует ГОСТ Кузнечик (блочный) + ChaCha20 (поточный)
//
// Архитектура шифрования (2 прохода):
//   plaintext → Kneschik-CBC (блочная цепочка) → ChaCha20 (поток)
//
// Ключевая схема (256-bit master → 3 subkey):
//   - knessKey (256 бит) → ГОСТ Кузнечик
//   - chachaKey (256 бит) → ChaCha20
//   - macKey (256 бит) → HMAC-комбинированный
//
// Формат зашифрованного пакета:
//   [nonce:12] [kness_ciphertext] [mac_tag:32]
// ============================================================

class RadioCipher {
public:
    static constexpr size_t KEY_SIZE = 32;
    static constexpr size_t NONCE_SIZE = 12;
    static constexpr size_t MAC_SIZE = 32;

    explicit RadioCipher(const std::array<uint8_t, KEY_SIZE>& masterKey);

    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& plaintext);
    std::vector<uint8_t> decrypt(const std::vector<uint8_t>& ciphertext);

    static constexpr const char* name() { return "RadioCipher-433"; }
    static constexpr const char* version() { return "1.0.0"; }

private:
    std::array<uint8_t, KEY_SIZE> masterKey_;
    std::array<uint8_t, KEY_SIZE> knessKey_;
    std::array<uint8_t, KEY_SIZE> chachaKey_;
    std::array<uint8_t, KEY_SIZE> macKey_;

    std::unique_ptr<Kneschik> kness_;
    std::unique_ptr<ChaCha20> chacha_;

    void deriveSubKeys(const std::array<uint8_t, KEY_SIZE>& masterKey);
    std::array<uint8_t, KEY_SIZE> deriveKey(const char* label, uint32_t counter);
    std::array<uint8_t, MAC_SIZE> computeMAC(const std::vector<uint8_t>& data);
    bool verifyMAC(const std::vector<uint8_t>& data,
                   const std::array<uint8_t, MAC_SIZE>& expectedMAC);
};
