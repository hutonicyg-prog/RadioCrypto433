#pragma once
#include "radio/radio.h"
#include "crypto/crypto_engine.h"
#include "encoder.h"
#include <functional>
#include <queue>
#include <mutex>
#include <atomic>

// Receiver module: receives, decrypts and dispatches packets
class Receiver {
public:
    Receiver(IRadioTransceiver& radio, CryptoEngine& crypto,
             uint8_t myAddress = 0x01);

    // Start receiving (blocks until stop() is called)
    void start();

    // Stop receiving
    void stop();

    // Set callback for received data packets
    using DataCallback = std::function<void(const Packet& pkt,
                                            std::span<const uint8_t> payload)>;
    void onDataPacket(DataCallback cb);

    // Set callback for specific data types
    using DroneCallback = std::function<void(const DataEncoder::DroneCommand& cmd,
                                              uint8_t fromAddr)>;
    void onDroneCommand(DroneCallback cb);

    using TextCallback = std::function<void(const DataEncoder::TextMessage& msg,
                                             uint8_t fromAddr)>;
    void onTextMessage(TextCallback cb);

    // Check if receiver is active
    bool isActive() const;

    // Get my address
    uint8_t getAddress() const;

    // Set my address
    void setAddress(uint8_t addr);

private:
    IRadioTransceiver& radio_;
    CryptoEngine& crypto_;
    uint8_t myAddr_;
    std::atomic<bool> active_;
    std::mutex mutex_;

    DataCallback dataCb_;
    DroneCallback droneCb_;
    TextCallback textCb_;

    void receiveLoop();
    bool processPacket(const std::vector<uint8_t>& raw);
    void dispatchPacket(const Packet& pkt, std::span<const uint8_t> payload,
                        uint8_t fromAddr);
};
