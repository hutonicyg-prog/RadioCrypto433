#include "transmitter.h"
#include <cstring>

Transmitter::Transmitter(IRadioTransceiver& radio, CryptoEngine& crypto,
                         uint8_t myAddress)
    : radio_(radio), crypto_(crypto), myAddr_(myAddress), seqNum_(0) {}

void Transmitter::preparePacket(Packet& pkt, DataType type, PacketType pktType,
                                 std::span<const uint8_t> payload,
                                 uint8_t dstAddr) {
    pkt.setDataType(type);
    pkt.setPacketType(pktType);
    pkt.setSequenceNum(nextSequence());
    pkt.setSrcAddr(myAddr_);
    pkt.setDstAddr(dstAddr);
    pkt.payload_.assign(payload.begin(), payload.end());
}

uint16_t Transmitter::nextSequence() {
    return seqNum_++;
}

bool Transmitter::send(const Packet& packet) {
    auto serialized = packet.serialize();
    auto encrypted = crypto_.encrypt(serialized);
    return radio_.transmit(encrypted);
}

bool Transmitter::send(DataType type, std::span<const uint8_t> payload,
                        uint8_t dstAddr) {
    Packet pkt(type, PacketType::DATA);
    preparePacket(pkt, type, PacketType::DATA, payload, dstAddr);
    return send(pkt);
}

bool Transmitter::sendWithCallback(DataType type, std::span<const uint8_t> payload,
                                    uint8_t dstAddr, SendCallback cb) {
    bool success = send(type, payload, dstAddr);
    if (cb) {
        cb(success, seqNum_);
    }
    return success;
}

void Transmitter::setAddress(uint8_t addr) {
    myAddr_ = addr;
}

uint8_t Transmitter::getAddress() const {
    return myAddr_;
}
