#include "protocol/packet.h"
#include <cstring>
#include <stdexcept>

Packet::Packet() {
    header_.sync[0] = 0xAA;
    header_.sync[1] = 0x55;
    header_.version = 1;
    header_.dataType = 0;
    header_.packetType = 0;
    header_.sequenceNum = 0;
    header_.payloadLength = 0;
    header_.timestamp = 0;
    header_.srcAddr = 0;
    header_.dstAddr = 0;
    std::fill(std::begin(header_.mac), std::end(header_.mac), 0);
}

Packet::Packet(DataType type, PacketType pktType, uint32_t timestamp)
    : Packet() {
    header_.dataType = static_cast<uint8_t>(type);
    header_.packetType = static_cast<uint8_t>(pktType);
    header_.timestamp = timestamp;
}

std::vector<uint8_t> Packet::serialize() const {
    std::vector<uint8_t> serialized(sizeof(PacketHeader) + payload_.size());

    // Serialize header
    std::memcpy(serialized.data(), &header_, sizeof(PacketHeader));

    // Serialize payload
    if (!payload_.empty()) {
        std::memcpy(serialized.data() + sizeof(PacketHeader),
                    payload_.data(), payload_.size());
    }

    return serialized;
}

Packet Packet::deserialize(std::span<const uint8_t> data) {
    if (data.size() < sizeof(PacketHeader)) {
        throw std::runtime_error("Data too short for packet header");
    }

    Packet pkt;
    std::memcpy(&pkt.header_, data.data(), sizeof(PacketHeader));

    // Validate sync bytes
    if (pkt.header_.sync[0] != 0xAA || pkt.header_.sync[1] != 0x55) {
        throw std::runtime_error("Invalid packet sync bytes");
    }

    size_t payloadSize = pkt.header_.payloadLength;
    if (data.size() < sizeof(PacketHeader) + payloadSize) {
        throw std::runtime_error("Data too short for packet payload");
    }

    pkt.payload_.assign(data.begin() + sizeof(PacketHeader),
                        data.begin() + sizeof(PacketHeader) + payloadSize);

    return pkt;
}

std::span<const uint8_t> Packet::getPayload() const {
    return payload_;
}

std::span<uint8_t> Packet::getPayload() {
    return payload_;
}

DataType Packet::getDataType() const {
    return static_cast<DataType>(header_.dataType);
}

void Packet::setDataType(DataType type) {
    header_.dataType = static_cast<uint8_t>(type);
}

PacketType Packet::getPacketType() const {
    return static_cast<PacketType>(header_.packetType);
}

void Packet::setPacketType(PacketType type) {
    header_.packetType = static_cast<uint8_t>(type);
}

uint16_t Packet::getSequenceNum() const {
    return header_.sequenceNum;
}

void Packet::setSequenceNum(uint16_t seq) {
    header_.sequenceNum = seq;
}

uint8_t Packet::getSrcAddr() const {
    return header_.srcAddr;
}

void Packet::setSrcAddr(uint8_t addr) {
    header_.srcAddr = addr;
}

uint8_t Packet::getDstAddr() const {
    return header_.dstAddr;
}

void Packet::setDstAddr(uint8_t addr) {
    header_.dstAddr = addr;
}
