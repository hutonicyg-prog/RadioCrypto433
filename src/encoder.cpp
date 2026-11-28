#include "encoder.h"
#include <cstring>
#include <stdexcept>

// === DRONE COMMANDS ===

std::vector<uint8_t> DataEncoder::encodeDroneCommand(const DroneCommand& cmd) {
    std::vector<uint8_t> data(16, 0);

    // cmd (1 byte) + padding (1 byte)
    data[0] = static_cast<uint8_t>(cmd.command);
    data[1] = 0;

    // param1 (4 bytes, float)
    float p1 = cmd.param1;
    std::memcpy(&data[2], &p1, sizeof(float));

    // param2 (4 bytes, float)
    float p2 = cmd.param2;
    std::memcpy(&data[6], &p2, sizeof(float));

    // priority (1 byte)
    data[10] = cmd.priority;

    // padding to 16 bytes
    std::fill(data.begin() + 11, data.end(), 0);

    return data;
}

DataEncoder::DroneCommand DataEncoder::decodeDroneCommand(std::span<const uint8_t> data) {
    if (data.size() < 16) {
        throw std::runtime_error("Drone command data too short");
    }

    DroneCommand cmd{};
    cmd.command = static_cast<DroneCmd>(data[0]);
    cmd.param1 = *reinterpret_cast<const float*>(&data[2]);
    cmd.param2 = *reinterpret_cast<const float*>(&data[6]);
    cmd.priority = data[10];

    return cmd;
}

// === RADIO (AUDIO STREAM) ===

std::vector<uint8_t> DataEncoder::encodeAudio(const AudioPacket& audio) {
    std::vector<uint8_t> data;
    data.reserve(4 + audio.samples.size());

    // codec (1 byte)
    data.push_back(audio.codec);
    // sampleRate (1 byte)
    data.push_back(audio.sampleRate);
    // channels (1 byte)
    data.push_back(audio.channels);
    // reserved (1 byte)
    data.push_back(0);

    // samples
    data.insert(data.end(), audio.samples.begin(), audio.samples.end());

    return data;
}

DataEncoder::AudioPacket DataEncoder::decodeAudio(std::span<const uint8_t> data) {
    if (data.size() < 4) {
        throw std::runtime_error("Audio data too short");
    }

    AudioPacket audio{};
    audio.codec = data[0];
    audio.sampleRate = data[1];
    audio.channels = data[2];
    audio.samples.assign(data.begin() + 4, data.end());

    return audio;
}

// === FILE TRANSFER ===

std::vector<uint8_t> DataEncoder::encodeFileHeader(const std::string& filename,
                                                    uint32_t filesize) {
    std::vector<uint8_t> data(32 + filename.size() + 1, 0);

    // filesize (4 bytes)
    std::memcpy(data.data(), &filesize, sizeof(uint32_t));

    // filename (null-terminated)
    std::memcpy(data.data() + 4, filename.c_str(), filename.size());

    return data;
}

std::pair<std::string, uint32_t> DataEncoder::decodeFileHeader(
                                                std::span<const uint8_t> data) {
    if (data.size() < 4) {
        throw std::runtime_error("File header data too short");
    }

    uint32_t filesize;
    std::memcpy(&filesize, data.data(), sizeof(uint32_t));

    // Find null-terminated filename
    std::string filename(reinterpret_cast<const char*>(data.data() + 4));

    return {filename, filesize};
}

// === TEXT MESSAGE ===

std::vector<uint8_t> DataEncoder::encodeText(const TextMessage& msg) {
    std::vector<uint8_t> data;
    data.reserve(12 + msg.text.size() + 1);

    // timestamp (4 bytes)
    uint32_t ts = msg.timestamp;
    data.insert(data.end(), reinterpret_cast<uint8_t*>(&ts),
                reinterpret_cast<uint8_t*>(&ts) + 4);

    // srcAddr (1 byte)
    data.push_back(msg.srcAddr);
    // dstAddr (1 byte)
    data.push_back(msg.dstAddr);
    // reserved (2 bytes)
    data.push_back(0);
    data.push_back(0);

    // text (null-terminated UTF-8)
    data.insert(data.end(), msg.text.begin(), msg.text.end());
    data.push_back(0); // null terminator

    return data;
}

DataEncoder::TextMessage DataEncoder::decodeText(std::span<const uint8_t> data) {
    if (data.size() < 8) {
        throw std::runtime_error("Text message data too short");
    }

    TextMessage msg{};
    std::memcpy(&msg.timestamp, data.data(), sizeof(uint32_t));
    msg.srcAddr = data[4];
    msg.dstAddr = data[5];

    // Find null-terminated text
    const char* textPtr = reinterpret_cast<const char*>(data.data() + 8);
    msg.text = std::string(textPtr);

    return msg;
}

// === IMAGE DATA ===

std::vector<uint8_t> DataEncoder::encodeImageHeader(const ImageMeta& meta) {
    std::vector<uint8_t> data(16, 0);

    std::memcpy(data.data(), &meta.width, sizeof(uint16_t));
    std::memcpy(data.data() + 2, &meta.height, sizeof(uint16_t));
    data[4] = meta.format;
    data[5] = 0; // reserved

    uint32_t chunkIdx = meta.chunkIndex;
    std::memcpy(data.data() + 6, &chunkIdx, sizeof(uint32_t));

    uint32_t totalChunks = meta.totalChunks;
    std::memcpy(data.data() + 10, &totalChunks, sizeof(uint32_t));

    return data;
}

DataEncoder::ImageMeta DataEncoder::decodeImageHeader(std::span<const uint8_t> data) {
    if (data.size() < 16) {
        throw std::runtime_error("Image header data too short");
    }

    ImageMeta meta{};
    std::memcpy(&meta.width, data.data(), sizeof(uint16_t));
    std::memcpy(&meta.height, data.data() + 2, sizeof(uint16_t));
    meta.format = data[4];
    std::memcpy(&meta.chunkIndex, data.data() + 6, sizeof(uint32_t));
    std::memcpy(&meta.totalChunks, data.data() + 10, sizeof(uint32_t));

    return meta;
}
