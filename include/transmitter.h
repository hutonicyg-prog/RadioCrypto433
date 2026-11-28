#pragma once
#include "radio/radio.h"
#include "crypto/crypto_engine.h"
#include <functional>

// Transmitter module: encrypts and sends packets via radio
class Transmitter {
public:
    Transmitter(IRadioTransceiver& radio, CryptoEngine& crypto,
                uint8_t myAddress = 0x01);

    // Send encrypted packet
    bool send(const Packet& packet);

    // Convenience: send with auto sequence number
    bool send(DataType type, std::span<const uint8_t> payload,
              uint8_t dstAddr = 0xFF); // 0xFF = broadcast

    // Send with callback for ACK
    using SendCallback = std::function<void(bool success, uint16_t seq)>;
    bool sendWithCallback(DataType type, std::span<const uint8_t> payload,
                          uint8_t dstAddr, SendCallback cb);

    // Get next sequence number
    uint16_t nextSequence();

    // Set my address
    void setAddress(uint8_t addr);
    uint8_t getAddress() const;

private:
    IRadioTransceiver& radio_;
    CryptoEngine& crypto_;
    uint8_t myAddr_;
    uint16_t seqNum_;

    void preparePacket(Packet& pkt, DataType type, PacketType pktType,
                       std::span<const uint8_t> payload,
                       uint8_t dstAddr);
};
