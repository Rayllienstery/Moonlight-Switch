#include "stream_latency_probe.hpp"

#include <algorithm>

StreamLatencyProbe& StreamLatencyProbe::instance() {
    static StreamLatencyProbe probe;
    return probe;
}

void StreamLatencyProbe::setEnabled(bool enabled) {
    m_enabled.store(enabled, std::memory_order_relaxed);
    if (!enabled)
        reset();
}

void StreamLatencyProbe::reset() {
    m_pictureHundredths.store(0, std::memory_order_relaxed);
    m_inputHundredths.store(0, std::memory_order_relaxed);
}

void StreamLatencyProbe::notePresented(const FrameLatencyTag& tag,
                                       uint64_t nowUs) {
    if (!enabled() || !tag.valid || tag.receiveTimeUs == 0)
        return;

    // Sunshine host path: 1/10 ms units → ms with 0.1 precision.
    const double hostMs = static_cast<double>(tag.hostTenths) / 10.0;

    // Client path: first packet receive → this present (µs → ms).
    double clientMs = 0.0;
    if (nowUs >= tag.receiveTimeUs) {
        clientMs = static_cast<double>(nowUs - tag.receiveTimeUs) / 1000.0;
        // Guard against clock glitches / paused sessions.
        clientMs = std::min(clientMs, 500.0);
    }

    const double totalMs = hostMs + clientMs;
    const auto hundredths =
        static_cast<uint32_t>(std::clamp(totalMs * 100.0, 0.0, 999999.0));
    m_pictureHundredths.store(hundredths, std::memory_order_relaxed);
}

void StreamLatencyProbe::sampleInputPath() {
    if (!enabled())
        return;

    uint32_t rtt = 0;
    uint32_t variance = 0;
    if (!LiGetEstimatedRttInfo(&rtt, &variance) || rtt == 0)
        return;

    // Gamepad packets ride the ENet control peer. One-way ≈ RTT/2.
    // Store hundredths so the HUD can show 0.01 ms (RTT itself is integer ms,
    // so values land on .00 / .50 unless variance smoothing is desired later).
    const double oneWayMs = static_cast<double>(rtt) * 0.5;
    const auto hundredths =
        static_cast<uint32_t>(std::clamp(oneWayMs * 100.0, 0.0, 999999.0));
    m_inputHundredths.store(hundredths, std::memory_order_relaxed);
}

float StreamLatencyProbe::pictureMs() const {
    return m_pictureHundredths.load(std::memory_order_relaxed) / 100.0f;
}

float StreamLatencyProbe::inputMs() const {
    return m_inputHundredths.load(std::memory_order_relaxed) / 100.0f;
}
