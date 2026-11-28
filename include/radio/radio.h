#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <functional>
#include "protocol/packet.h"

// Abstract interface for radio transceiver
// Implementations: MockRadio (for testing/demo), CC1101Radio (ESP32), RTLSDRRadio
class IRadioTransceiver {
public:
    virtual ~IRadioTransceiver() = default;

    // Initialize the radio module
    virtual bool init() = 0;

    // Deinitialize
    virtual void deinit() = 0;

    // Set frequency in MHz (for 433 MHz modules: 433.05, 433.07, 433.92)
    virtual bool setFrequencyMHz(float freq) = 0;

    // Set transmission power (dBm)
    virtual bool setTransmitPower(int dbm) = 0;

    // Set data rate (bits per second)
    virtual bool setDataRate(uint32_t bps) = 0;

    // Transmit raw bytes
    virtual bool transmit(std::span<const uint8_t> data) = 0;

    // Receive raw bytes (blocking with timeout in ms)
    // Returns number of bytes received, -1 on timeout/error
    virtual int32_t receive(std::span<uint8_t> buffer, int32_t timeoutMs = 1000) = 0;

    // Get RSSI (Received Signal Strength Indicator)
    virtual int16_t getRSSI() const = 0;

    // Set callback for packet reception
    using ReceiveCallback = std::function<void(const Packet&)>;
    virtual void setReceiveCallback(ReceiveCallback cb) = 0;

    // Start/stop receiving in background
    virtual void startReceiving() = 0;
    virtual void stopReceiving() = 0;

    // Check if radio is ready
    virtual bool isReady() const = 0;
};
