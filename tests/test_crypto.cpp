#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <cstdint>
#include <cstring>

#include "crypto/chacha20.h"
#include "protocol/packet.h"
#include "encoder.h"

static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    std::cout << "  [" << ++tests_run << "] " << name << " ... ";

#define ASSERT_EQ(a, b) \
    do { \
        auto _a = (a), _b = (b); \
        if (!(_a == _b)) { \
            std::cout << "FAIL (" << #a << " != " << #b << ")\n"; \
            ++tests_failed; return; \
        } \
    } while(0)

#define ASSERT_TRUE_S(cond, msg) \
    do { \
        if (!(cond)) { \
            std::cout << "FAIL: " << msg << "\n"; \
            ++tests_failed; return; \
        } \
    } while(0)

#define PASS() std::cout << "PASS\n"; ++tests_passed

static void testChaCha20Basic() {
    TEST("ChaCha20 basic encrypt/decrypt roundtrip");
    std::array<uint8_t, ChaCha20::KEY_SIZE> key{};
    for (size_t i = 0; i < key.size(); ++i) key[i] = static_cast<uint8_t>(i + 1);
    std::array<uint8_t, ChaCha20::NONCE_SIZE> nonce{};
    for (size_t i = 0; i < nonce.size(); ++i) nonce[i] = static_cast<uint8_t>(i + 10);

    ChaCha20 cipher(key, nonce);
    std::vector<uint8_t> plaintext = {0x48, 0x65, 0x6c, 0x6c, 0x6f};
    std::string plain_str(reinterpret_cast<char*>(plaintext.data()), plaintext.size());

    cipher.crypt(plaintext);
    std::string enc_str(reinterpret_cast<char*>(plaintext.data()), plaintext.size());
    ASSERT_TRUE_S(enc_str != plain_str, "Encrypted data should differ");

    cipher.crypt(plaintext);
    std::string dec_str(reinterpret_cast<char*>(plaintext.data()), plaintext.size());
    ASSERT_EQ(plain_str, dec_str);
    PASS();
}

static void testPacketBasic() {
    TEST("Packet serialize/deserialize");
    Packet pkt(DataType::DRONE_COMMAND, PacketType::DATA, 12345);
    pkt.setSequenceNum(42);
    pkt.setSrcAddr(0x01);
    pkt.setDstAddr(0x02);
    pkt.payload_ = {0xAA, 0xBB, 0xCC};
    pkt.header_.payloadLength = static_cast<uint32_t>(pkt.payload_.size());

    auto serialized = pkt.serialize();
    auto deserialized = Packet::deserialize(serialized);
    ASSERT_EQ(deserialized.getDataType(), DataType::DRONE_COMMAND);
    ASSERT_EQ(deserialized.getSequenceNum(), (uint16_t)42);
    ASSERT_EQ(deserialized.getPayload().size(), (size_t)3);
    PASS();
}

static void testEncoderDroneCommand() {
    TEST("DataEncoder drone command");
    DataEncoder::DroneCommand cmd;
    cmd.command = DataEncoder::DroneCmd::MOVE_FORWARD;
    cmd.param1 = 2.5f;
    cmd.param2 = 0.0f;
    cmd.priority = 5;

    auto encoded = DataEncoder::encodeDroneCommand(cmd);
    ASSERT_EQ(encoded.size(), (size_t)16);

    auto decoded = DataEncoder::decodeDroneCommand(encoded);
    ASSERT_EQ(decoded.command, DataEncoder::DroneCmd::MOVE_FORWARD);
    PASS();
}

int main() {
    std::cout << "============================================" << std::endl;
    std::cout << "  Unit Tests - RadioCrypto433 (minimal)" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << std::endl;

    testChaCha20Basic();
    testPacketBasic();
    testEncoderDroneCommand();

    std::cout << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "  Results: " << tests_passed << "/" << tests_run << " passed (" << tests_failed << " failed)" << std::endl;
    std::cout << "============================================" << std::endl;

    return tests_failed > 0 ? 1 : 0;
}
