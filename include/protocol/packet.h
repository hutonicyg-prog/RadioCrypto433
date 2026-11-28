#pragma once
#include <cstdint>
#include <vector>
#include <span>
#include <array>
#include <string_view>
#include <stdexcept>

enum class DataType : uint8_t {
    DRONE_COMMAND  = 0x01,  // Управление дроном
    RADIO_AUDIO    = 0x02,  // Рации (аудиопоток)
    FILE_TRANSFER  = 0x03,  // Передача файлов
    TEXT_MESSAGE   = 0x04,  // Текстовые сообщения
    IMAGE_DATA     = 0x05   // Изображения
};

enum class PacketType : uint8_t {
    DATA       = 0x01,
    ACK        = 0x02,
    HANDSHAKE  = 0x03,
    KEEPALIVE  = 0x04,
    ERROR_PKT  = 0xFF
};

#pragma pack(push, 1)
struct PacketHeader {
    uint8_t  sync[2];       // Synchronous bytes: 0xAA, 0x55
    uint8_t  version;       // Protocol version
    uint8_t  dataType;      // DataType enum
    uint8_t  packetType;    // PacketType enum
    uint16_t sequenceNum;   // Sequence number for ordering
    uint32_t payloadLength; // Length of payload in bytes
    uint32_t timestamp;     // Timestamp in ms
    uint8_t  srcAddr;       // Source address
    uint8_t  dstAddr;       // Destination address
    uint8_t  reserved[3];   // Padding
    uint8_t  mac[32];       // Authentication MAC
};
#pragma pack(pop)

// PacketHeader size: 49 bytes (may vary by compiler, use sizeof() for actual)

class Packet {
public:
    PacketHeader header_;
    std::vector<uint8_t> payload_;

    Packet();
    explicit Packet(DataType type, PacketType pktType, uint32_t timestamp = 0);

    // Serialize to bytes (header + payload, MAC not included in serialization)
    std::vector<uint8_t> serialize() const;

    // Deserialize from bytes
    static Packet deserialize(std::span<const uint8_t> data);

    // Get raw payload bytes (without header/MAC)
    std::span<const uint8_t> getPayload() const;
    std::span<uint8_t> getPayload();

    // Helper methods
    DataType getDataType() const;
    void setDataType(DataType type);
    PacketType getPacketType() const;
    void setPacketType(PacketType type);
    uint16_t getSequenceNum() const;
    void setSequenceNum(uint16_t seq);
    uint8_t getSrcAddr() const;
    void setSrcAddr(uint8_t addr);
    uint8_t getDstAddr() const;
    void setDstAddr(uint8_t addr);
};
