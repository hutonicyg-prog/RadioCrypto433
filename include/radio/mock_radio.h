#pragma once
#include "radio/radio.h"
#include <queue>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <random>
#include <cmath>

// Mock radio for testing/demo without hardware
// Simulates 433 MHz RF module behavior with software callback
class MockRadio : public IRadioTransceiver {
public:
    MockRadio();
    ~MockRadio() override;

    bool init() override;
    void deinit() override;
    bool setFrequencyMHz(float freq) override;
    bool setTransmitPower(int dbm) override;
    bool setDataRate(uint32_t bps) override;
    bool transmit(std::span<const uint8_t> data) override;
    int32_t receive(std::span<uint8_t> buffer, int32_t timeoutMs) override;
    int16_t getRSSI() const override;
    void setReceiveCallback(ReceiveCallback cb) override;
    void startReceiving() override;
    void stopReceiving() override;
    bool isReady() const override;

    // Simulate incoming packet (for testing)
    void simulatePacket(const std::vector<uint8_t>& data);

    // Set simulated noise level (0.0 - 1.0)
    void setNoiseLevel(float level);

private:
    std::atomic<bool> active_;
    std::atomic<int16_t> rssi_;
    std::mutex rxMutex_;
    std::queue<std::vector<uint8_t>> rxQueue_;
    std::condition_variable rxCV_;

    ReceiveCallback rxCallback_;
    std::thread rxThread_;

    float noiseLevel_;
    float frequency_;
    int txPower_;
    uint32_t dataRate_;
    bool ready_;

    std::mt19937 rng_;

    void rxLoop();
    bool isNoisePacket();
};
