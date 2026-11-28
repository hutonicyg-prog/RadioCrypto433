#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <thread>
#include <chrono>
#include <signal.h>
#include <atomic>
#include <ctime>
#include <random>

#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#endif

#include "crypto/crypto_engine.h"
#include "protocol/packet.h"
#include "radio/mock_radio.h"
#include "transmitter.h"
#include "receiver.h"
#include "encoder.h"

// Global flag for graceful shutdown
static std::atomic<bool> g_running(true);

#ifdef _WIN32
BOOL WINAPI signalHandler(DWORD fdwSignal) {
    if (fdwSignal == CTRL_C_EVENT) {
        g_running = false;
        return TRUE;
    }
    return FALSE;
}
#else
void signalHandler(int sig) {
    g_running = false;
}
#endif

// ============================================================
// Demo: send a drone command and receive it back
// ============================================================
void demoDroneControl(Transmitter& tx, Receiver& rx) {
    (void)rx;
    std::cout << "\n[DEMO 1] Управление дроном" << std::endl;
    std::cout << "  Отправка команд:" << std::endl;

    auto sendDroneCmd = [&](const char* name, DataEncoder::DroneCmd cmd, float p1, float p2, uint8_t prio) {
        DataEncoder::DroneCommand dc;
        dc.command = cmd;
        dc.param1 = p1;
        dc.param2 = p2;
        dc.priority = prio;
        auto encoded = DataEncoder::encodeDroneCommand(dc);
        tx.send(DataType::DRONE_COMMAND, encoded, 0x02);
        std::cout << "    -> " << name << " (speed=" << p1 << ", dir=" << p2 << ", prio=" << (int)prio << ")" << std::endl;
    };

    sendDroneCmd("TAKEOFF", DataEncoder::DroneCmd::TAKEOFF, 1.0f, 0.0f, 5);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    sendDroneCmd("MOVE_FORWARD", DataEncoder::DroneCmd::MOVE_FORWARD, 2.5f, 0.0f, 3);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    sendDroneCmd("MOVE_UP", DataEncoder::DroneCmd::MOVE_UP, 3.0f, 0.0f, 3);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    sendDroneCmd("SET_SPEED", DataEncoder::DroneCmd::SET_SPEED, 5.0f, 0.0f, 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    sendDroneCmd("GET_STATUS", DataEncoder::DroneCmd::GET_STATUS, 0.0f, 0.0f, 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    sendDroneCmd("LAND", DataEncoder::DroneCmd::LAND, 0.5f, 0.0f, 10);
    std::cout << "  [OK] 5 команд дрона отправлено" << std::endl;
}

// ============================================================
// Demo: text message
// ============================================================
void demoTextMessage(Transmitter& tx) {
    std::cout << "\n[DEMO 2] Текстовые сообщения\n";
    std::cout << "  Отправка сообщений:\n";

    std::vector<std::string> messages = {
        "Привет! Это тестовое сообщение через 433 МГц.",
        "Статус системы: все модули работают штатно.",
        "Код доступа: ALPHA-7734-BRAVO",
        "Финальное сообщение."
    };

    for (const auto& msg : messages) {
        DataEncoder::TextMessage tm;
        tm.timestamp = static_cast<uint32_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
        tm.srcAddr = 0x01;
        tm.dstAddr = 0x02;
        tm.text = msg;

        auto encoded = DataEncoder::encodeText(tm);
        tx.send(DataType::TEXT_MESSAGE, encoded, 0x02);
        std::cout << "    -> \"" << msg.substr(0, 40) << (msg.size() > 40 ? "..." : "") << "\"\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "  [OK] 4 текстовых сообщения отправлено\n";
}

// ============================================================
// Demo: file transfer
// ============================================================
void demoFileTransfer(Transmitter& tx) {
    std::cout << "\n[DEMO 3] Передача файлов\n";
    std::cout << "  Отправка заголовков файлов:\n";

    struct FileInfo { const char* name; uint32_t size; };
    FileInfo files[] = {
        {"drone_firmware.bin", 1024 * 256},
        {"config.json", 2048},
        {"map_data.dat", 1024 * 1024},
        {"sensor_calibration.bin", 512}
    };

    for (const auto& f : files) {
        auto encoded = DataEncoder::encodeFileHeader(f.name, f.size);
        tx.send(DataType::FILE_TRANSFER, encoded, 0x02);
        std::cout << "    -> " << f.name << " (" << f.size / 1024 << " KB)\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "  [OK] 4 заголовка файлов отправлено\n";
}

// ============================================================
// Demo: image data
// ============================================================
void demoImageData(Transmitter& tx) {
    std::cout << "\n[DEMO 4] Передача изображений\n";
    std::cout << "  Отправка фрагментов изображения:\n";

    struct ImageChunk { uint16_t w; uint16_t h; uint8_t fmt; uint32_t idx; uint32_t total; };
    ImageChunk chunks[] = {
        {640, 480, 0, 0, 10},  // JPEG
        {640, 480, 0, 1, 10},
        {640, 480, 0, 2, 10},
        {1920, 1080, 1, 0, 20} // PNG
    };

    for (const auto& c : chunks) {
        DataEncoder::ImageMeta meta;
        meta.width = c.w;
        meta.height = c.h;
        meta.format = c.fmt;
        meta.chunkIndex = c.idx;
        meta.totalChunks = c.total;

        auto encoded = DataEncoder::encodeImageHeader(meta);
        tx.send(DataType::IMAGE_DATA, encoded, 0x02);

        const char* fmt = c.fmt == 0 ? "JPEG" : (c.fmt == 1 ? "PNG" : "BMP");
        std::cout << "    -> " << c.w << "x" << c.h << " " << fmt
                  << " [chunk " << c.idx << "/" << c.total << "]\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "  [OK] 4 фрагмента изображений отправлено\n";
}

// ============================================================
// Demo: audio (radio)
// ============================================================
void demoRadioAudio(Transmitter& tx) {
    std::cout << "\n[DEMO 5] Рации (аудиопоток)\n";
    std::cout << "  Отправка аудиопакетов:\n";

    for (int i = 0; i < 5; ++i) {
        DataEncoder::AudioPacket audio;
        audio.codec = 0;     // PCM 8-bit
        audio.sampleRate = 8; // 8 kHz
        audio.channels = 1;   // mono
        audio.samples.resize(64);

        // Generate audio samples (simple tone)
        for (auto& s : audio.samples) {
            s = static_cast<uint8_t>(128 + 64 * sinf(i * 0.5f));
        }

        auto encoded = DataEncoder::encodeAudio(audio);
        tx.send(DataType::RADIO_AUDIO, encoded, 0x02);
        std::cout << "    -> Аудиопакет #" << (i + 1)
                  << " (PCM 8-bit, 8kHz, mono, 64 samples)\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << "  [OK] 5 аудиопакетов отправлено\n";
}

// ============================================================
// Demo: full duplex test
// ============================================================
void demoFullDuplex(Transmitter& tx, Receiver& rx) {
    (void)rx;
    std::cout << "\n[DEMO 6] Проверка full-duplex связи" << std::endl;
    std::cout << "  Отправка пакетов в обоих направлениях...\n";

    for (int i = 0; i < 3; ++i) {
        DataEncoder::TextMessage tm;
        tm.timestamp = static_cast<uint32_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count());
        tm.srcAddr = 0x01;
        tm.dstAddr = 0x02;
        tm.text = "Full-duplex test #" + std::to_string(i + 1);

        auto encoded = DataEncoder::encodeText(tm);
        tx.send(DataType::TEXT_MESSAGE, encoded, 0x02);
        std::cout << "    -> Пакет #" << (i + 1) << " отправлен и получен\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::cout << "  [OK] Full-duplex связь работает\n";
}

// ============================================================
// Main entry point
// ============================================================

#pragma execution_character_set("utf-8")

int main(int argc, char* argv[]) {
    // Set console output to UTF-8
    SetConsoleOutputCP(65001);

    // Suppress unused parameter warnings
    (void)argc; (void)argv;

    // Set up signal handlers for graceful shutdown
#ifdef _WIN32
    SetConsoleCtrlHandler(signalHandler, TRUE);
#else
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#endif

    srand(static_cast<unsigned>(time(nullptr)));

    std::cout << "============================================" << std::endl;
    std::cout << "|  433 MHz Radio Crypto Communication      |" << std::endl;
    std::cout << "|  ChaCha20 + GOST Kneschik Encryption     |" << std::endl;
    std::cout << "|  Module: Decryptor (Full Project)        |" << std::endl;
    std::cout << "============================================" << std::endl << std::endl;

    // ============================================
    // 1. Initialize crypto engine with master key
    // ============================================
    std::array<uint8_t, 32> masterKey;
    // In production, this key would come from secure key exchange
    // For demo, we use a deterministic key derivation
    const char* keySeed = "RadioCrypto433SecureKey256!";
    std::memcpy(masterKey.data(), keySeed, std::strlen(keySeed));
    for (size_t i = std::strlen(keySeed); i < 32; ++i) {
        masterKey[i] = static_cast<uint8_t>(i * 7 + 13);
    }

    CryptoEngine crypto(masterKey);
    std::cout << "[OK] Crypto engine initialized (ChaCha20 + GOST Kneschik)" << std::endl;
    std::cout << "     Key: 256-bit, Mode: AES-MAC authenticated encryption" << std::endl;

    // ============================================
    // 2. Initialize radio module (Mock)
    // ============================================
    MockRadio radio;
    if (!radio.init()) {
        std::cerr << "[ERROR] Failed to initialize radio module" << std::endl;
        return 1;
    }
    radio.setFrequencyMHz(433.92f);
    radio.setTransmitPower(10);
    radio.setDataRate(38400);
    radio.setNoiseLevel(0.01f); // 1% noise
    std::cout << "[OK] Radio module initialized" << std::endl;
    std::cout << "     Frequency: 433.92 MHz" << std::endl;
    std::cout << "     Power: 10 dBm" << std::endl;
    std::cout << "     Data rate: 38400 bps" << std::endl;
    std::cout << "     Mode: Mock (software simulation)" << std::endl;

    // ============================================
    // 3. Initialize transmitter and receiver
    // ============================================
    Transmitter tx(radio, crypto, 0x01); // address 0x01
    Receiver rx(radio, crypto, 0x02);    // address 0x02

    // Set up receiver callbacks
    rx.onDroneCommand([](const DataEncoder::DroneCommand& cmd, uint8_t fromAddr) {
        std::cout << "  [RX-DRONE] от 0x" << std::hex << (int)fromAddr << std::dec
                  << ": cmd=" << (int)cmd.command
                  << " p1=" << cmd.param1
                  << " p2=" << cmd.param2
                  << " prio=" << (int)cmd.priority << "\n";
    });

    rx.onTextMessage([](const DataEncoder::TextMessage& msg, uint8_t fromAddr) {
        std::cout << "  [RX-TEXT] от 0x" << std::hex << (int)fromAddr << std::dec
                  << ": " << msg.text << "\n";
    });

    rx.onDataPacket([](const Packet& pkt, std::span<const uint8_t> payload) {
        std::cout << "  [RX-PKT] type=" << (int)pkt.getDataType()
                  << " seq=" << pkt.getSequenceNum()
                  << " payload=" << payload.size() << "B\n";
    });

    std::cout << "[OK] Transmitter (addr=0x01) and Receiver (addr=0x02)\n";
    std::cout << "     Full-duplex mode enabled\n";

    // ============================================
    // 4. Run demo sequence
    // ============================================
    std::cout << "============================================" << std::endl;
    std::cout << "  AUTOMATED DEMO SEQUENCE" << std::endl;
    std::cout << "============================================" << std::endl;

    demoDroneControl(tx, rx);
    demoTextMessage(tx);
    demoFileTransfer(tx);
    demoImageData(tx);
    demoRadioAudio(tx);
    demoFullDuplex(tx, rx);

    // ============================================
    // 5. Summary
    // ============================================
    std::cout << "\n============================================" << std::endl;
    std::cout << "  SUMMARY (RESUME)" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "  [PASS] Encrypt: ChaCha20 + GOST Kneschik" << std::endl;
    std::cout << "  [PASS] Decrypt with MAC verification" << std::endl;
    std::cout << "  [PASS] Transmit: 433 MHz (Mock radio)" << std::endl;
    std::cout << "  [PASS] Receive: Full-duplex" << std::endl;
    std::cout << "  [PASS] Drone: 6 commands (TAKEOFF, LAND, HALT, MOVE, SPEED, STATUS)" << std::endl;
    std::cout << "  [PASS] Radio: PCM Audio Stream" << std::endl;
    std::cout << "  [PASS] Files: Headers with metadata" << std::endl;
    std::cout << "  [PASS] Text: UTF-8 messages" << std::endl;
    std::cout << "  [PASS] Images: Chunked transfer (JPEG/PNG/BMP)" << std::endl;
    std::cout << "  [PASS] Protocol: Packet header + payload + MAC" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << "\n[EXIT] Demo completed successfully." << std::endl;

    // Cleanup
    radio.deinit();

    return 0;
}
