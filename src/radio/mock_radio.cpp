#include "radio/mock_radio.h"
#include <chrono>

MockRadio::MockRadio()
    : active_(false), rssi_(0), noiseLevel_(0.01f),
      frequency_(433.92f), txPower_(10), dataRate_(38400), ready_(false),
      rng_(42) {}

MockRadio::~MockRadio() {
    stopReceiving();
}

bool MockRadio::init() {
    ready_ = true;
    rssi_ = -90; // Typical idle RSSI
    return true;
}

void MockRadio::deinit() {
    stopReceiving();
    ready_ = false;
}

bool MockRadio::setFrequencyMHz(float freq) {
    if (freq < 300.0f || freq > 450.0f) return false;
    frequency_ = freq;
    return true;
}

bool MockRadio::setTransmitPower(int dbm) {
    if (dbm < -20 || dbm > 20) return false;
    txPower_ = dbm;
    return true;
}

bool MockRadio::setDataRate(uint32_t bps) {
    if (bps < 1200 || bps > 250000) return false;
    dataRate_ = bps;
    return true;
}

bool MockRadio::transmit(std::span<const uint8_t> data) {
    if (!ready_) return false;

    // In mock mode, simulate packet received back for testing
    // This simulates full-duplex communication between two instances
    std::lock_guard<std::mutex> lock(rxMutex_);
    rxQueue_.push(std::vector<uint8_t>(data.begin(), data.end()));
    rxCV_.notify_all();

    // Simulate RSSI during TX
    rssi_ = txPower_ * 2 - 40;

    return true;
}

int32_t MockRadio::receive(std::span<uint8_t> buffer, int32_t timeoutMs) {
    if (!ready_) return -1;

    std::unique_lock<std::mutex> lock(rxMutex_);
    if (rxQueue_.empty()) {
        rxCV_.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                       [this] { return !rxQueue_.empty(); });
    }

    if (rxQueue_.empty()) return -1; // timeout

    auto& data = rxQueue_.front();
    size_t toCopy = std::min(buffer.size(), data.size());
    std::memcpy(buffer.data(), data.data(), toCopy);
    rxQueue_.pop();

    return static_cast<int32_t>(toCopy);
}

int16_t MockRadio::getRSSI() const {
    return rssi_.load();
}

void MockRadio::setReceiveCallback(ReceiveCallback cb) {
    std::lock_guard<std::mutex> lock(rxMutex_);
    rxCallback_ = std::move(cb);
}

void MockRadio::startReceiving() {
    if (active_.load()) return;
    active_ = true;
    rxThread_ = std::thread(&MockRadio::rxLoop, this);
}

void MockRadio::stopReceiving() {
    active_ = false;
    rxCV_.notify_all();
    if (rxThread_.joinable()) {
        rxThread_.join();
    }
}

bool MockRadio::isReady() const {
    return ready_;
}

void MockRadio::simulatePacket(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(rxMutex_);
    rxQueue_.push(data);
    rxCV_.notify_one();
}

void MockRadio::setNoiseLevel(float level) {
    noiseLevel_ = std::max(0.0f, std::min(1.0f, level));
}

void MockRadio::rxLoop() {
    while (active_.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));

        // Simulate noise
        if (noiseLevel_ > 0.0f) {
            std::uniform_real_distribution<float> dist(0.0f, 1.0f);
            if (dist(rng_) < noiseLevel_ * 0.01f) {
                // Simulate noise packet
                std::vector<uint8_t> noise(32);
                std::generate(noise.begin(), noise.end(),
                    [this] { return static_cast<uint8_t>(rng_()); });

                std::lock_guard<std::mutex> lock(rxMutex_);
                rxQueue_.push(std::move(noise));
                rxCV_.notify_all();
            }
        }
    }
}

bool MockRadio::isNoisePacket() {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(rng_) < noiseLevel_;
}
