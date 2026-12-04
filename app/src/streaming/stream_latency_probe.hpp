//
//  stream_latency_probe.hpp
//  Moonlight
//
//  Lock-free publish of input / picture latency for Stability HUD.
//  Decode and render threads only do atomic stores; the UI thread only loads.
//

#pragma once

#include <Limelight.h>

#include <atomic>
#include <cstdint>

struct FrameLatencyTag {
    uint64_t receiveTimeUs = 0;
    uint16_t hostTenths = 0; // Sunshine frameHostProcessingLatency (0.1 ms)
    bool valid = false;
};

class StreamLatencyProbe {
  public:
    static StreamLatencyProbe& instance();

    void setEnabled(bool enabled);
    bool enabled() const {
        return m_enabled.load(std::memory_order_relaxed);
    }

    // Render / UI thread after a real frame was drawn.
    void notePresented(const FrameLatencyTag& tag, uint64_t nowUs);

    // UI sampler: refreshes one-way input estimate from ENet RTT (same channel
    // as gamepad packets). TryLock inside Limelight — never blocks the peer.
    void sampleInputPath();

    // Latest values in milliseconds (0.01 ms resolution via hundredths store).
    float pictureMs() const;
    float inputMs() const;

    void reset();

  private:
    StreamLatencyProbe() = default;

    std::atomic<bool> m_enabled{false};
    std::atomic<uint32_t> m_pictureHundredths{0}; // units of 0.01 ms
    std::atomic<uint32_t> m_inputHundredths{0};
};
