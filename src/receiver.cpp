#include "receiver.h"
#include "encoder.h"
#include <thread>
#include <iostream>

Receiver::Receiver(IRadioTransceiver& radio, CryptoEngine& crypto,
                   uint8_t myAddress)
    : radio_(radio), crypto_(crypto), myAddr_(myAddress), active_(false) {}

void Receiver::onDataPacket(DataCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    dataCb_ = std::move(cb);
}

void Receiver::onDroneCommand(DroneCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    droneCb_ = std::move(cb);
}

void Receiver::onTextMessage(TextCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    textCb_ = std::move(cb);
}

bool Receiver::isActive() const {
    return active_.load();
}

uint8_t Receiver::getAddress() const {
    return myAddr_;
}

void Receiver::setAddress(uint8_t addr) {
    myAddr_ = addr;
}

void Receiver::start() {
    if (active_.load()) return;
    active_ = true;

    // Set receive callback on radio
    radio_.setReceiveCallback([this](const Packet&) {
        // Raw radio callback - we use blocking receive instead
    });

    radio_.startReceiving();
    receiveLoop();
}

void Receiver::stop() {
    active_ = false;
    radio_.stopReceiving();
}

void Receiver::receiveLoop() {
    std::vector<uint8_t> buffer(4096);

    while (active_.load()) {
        int32_t received = radio_.receive(buffer, 1000);
        if (received < 0) continue; // timeout or error

        std::vector<uint8_t> rawData(buffer.begin(), buffer.begin() + received);
        processPacket(rawData);
    }
}

bool Receiver::processPacket(const std::vector<uint8_t>& rawData) {
    try {
        // Decrypt
        auto decrypted = crypto_.decrypt(rawData);

        // Deserialize packet
        Packet pkt = Packet::deserialize(
            std::span<const uint8_t>(decrypted.data(), decrypted.size()));

        // Check address (accept if broadcast or directed to us)
        if (pkt.getDstAddr() != 0xFF && pkt.getDstAddr() != myAddr_) {
            return false; // Not for us
        }

        dispatchPacket(pkt, pkt.getPayload(), pkt.getSrcAddr());
        return true;
    } catch (const std::exception& e) {
        // Decryption or parsing failed (tampered packet, wrong key, etc.)
        return false;
    }
}

void Receiver::dispatchPacket(const Packet& pkt,
                               std::span<const uint8_t> payload,
                               uint8_t fromAddr) {
    std::lock_guard<std::mutex> lock(mutex_);

    // Call generic data callback
    if (dataCb_) {
        dataCb_(pkt, payload);
    }

    // Dispatch by data type
    switch (pkt.getDataType()) {
        case DataType::DRONE_COMMAND: {
            if (droneCb_) {
                auto cmd = DataEncoder::decodeDroneCommand(payload);
                droneCb_(cmd, fromAddr);
            }
            break;
        }
        case DataType::TEXT_MESSAGE: {
            if (textCb_) {
                auto msg = DataEncoder::decodeText(payload);
                textCb_(msg, fromAddr);
            }
            break;
        }
        case DataType::RADIO_AUDIO:
        case DataType::FILE_TRANSFER:
        case DataType::IMAGE_DATA:
            // Generic handlers only
            break;
    }
}
