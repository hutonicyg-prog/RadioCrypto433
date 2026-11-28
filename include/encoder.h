#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <span>
#include <array>
#include "protocol/packet.h"

// Encoder/decoder for different data types
class DataEncoder {
public:
    // === DRONE COMMANDS ===
    enum class DroneCmd : uint8_t {
        TAKEOFF     = 0x01,
        LAND         = 0x02,
        HALT         = 0x03,
        MOVE_FORWARD = 0x10,
        MOVE_BACK    = 0x11,
        MOVE_LEFT    = 0x12,
        MOVE_RIGHT   = 0x13,
        MOVE_UP      = 0x14,
        MOVE_DOWN    = 0x15,
        SET_SPEED    = 0x20,
        GET_STATUS   = 0x30,
        SET_POSITION = 0x31
    };

    struct DroneCommand {
        DroneCmd command;
        float param1; // speed, altitude, etc.
        float param2; // direction, distance, etc.
        uint8_t priority; // 0-255
    };

    static std::vector<uint8_t> encodeDroneCommand(const DroneCommand& cmd);
    static DroneCommand decodeDroneCommand(std::span<const uint8_t> data);

    // === RADIO (AUDIO STREAM) ===
    struct AudioPacket {
        uint8_t codec;        // 0 = PCM 8-bit, 1 = OPUS
        uint8_t sampleRate;   // 8kHz, 16kHz, 44.1kHz
        uint8_t channels;     // 1 = mono, 2 = stereo
        std::vector<uint8_t> samples; // raw audio samples
    };

    static std::vector<uint8_t> encodeAudio(const AudioPacket& audio);
    static AudioPacket decodeAudio(std::span<const uint8_t> data);

    // === FILE TRANSFER ===
    struct FileHeader {
        uint32_t fileSize;
        uint8_t  reserved[28]; // padded to 32 bytes
        // filename stored in payload
    };

    static std::vector<uint8_t> encodeFileHeader(const std::string& filename,
                                                  uint32_t filesize);
    static std::pair<std::string, uint32_t> decodeFileHeader(
                                                    std::span<const uint8_t> data);

    // === TEXT MESSAGE ===
    struct TextMessage {
        uint32_t timestamp;
        uint8_t  srcAddr;
        uint8_t  dstAddr;
        std::string text; // UTF-8
    };

    static std::vector<uint8_t> encodeText(const TextMessage& msg);
    static TextMessage decodeText(std::span<const uint8_t> data);

    // === IMAGE DATA ===
    struct ImageMeta {
        uint16_t width;
        uint16_t height;
        uint8_t  format;  // 0 = JPEG, 1 = PNG, 2 = BMP
        uint32_t chunkIndex; // sequential chunk number
        uint32_t totalChunks;
    };

    static std::vector<uint8_t> encodeImageHeader(const ImageMeta& meta);
    static ImageMeta decodeImageHeader(std::span<const uint8_t> data);
};
