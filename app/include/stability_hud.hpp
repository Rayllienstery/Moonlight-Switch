//
//  stability_hud.hpp
//  Moonlight
//
//  Compact top-of-stream stability strip (graphs, not text walls).
//

#pragma once

#include "MoonlightSession.hpp"

#include <nanovg.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

class StabilityHud {
  public:
    void reset();
    void sample(const SessionStats& stats, int targetFps, int bitrateKbps,
                int resolutionLabel);
    void draw(NVGcontext* vg, float x, float y, float width) const;

    static constexpr float kHeight = 56.0f;

  private:
    static constexpr size_t kHistory = 48;

    enum class Health { Ok, Warn, Bad };

    struct Series {
        std::array<float, kHistory> values{};
        size_t count = 0;
        size_t next = 0;

        void push(float value);
        float latest() const;
        float maxAbs() const;
    };

    Series hostFps;
    Series receivedFps;
    Series renderedFps;
    Series downMbps;
    Series rttMs;
    Series jitterMs;
    Series dropRate;
    Series inputMs;
    Series pictureMs;

    uint32_t lastDropped = 0;
    bool haveDroppedBaseline = false;
    std::string resolutionText;
    float targetFps = 60.0f;
    float targetMbps = 10.0f;

    std::chrono::steady_clock::time_point lastSample{};

    static Health fpsHealth(float host, float received, float target);
    // Bitrate cap is informational; under-max is fine when FPS holds.
    static Health downHealth();
    static Health rttHealth(float rtt);
    static Health jitterHealth(float jitter);
    static Health dropHealth(float dropsPerSec);
    static Health latencyHealth(float input, float picture);

    static NVGcolor healthFill(Health health);
    static void drawPanel(NVGcontext* vg, float x, float y, float w, float h,
                          const char* title, Health health,
                          const Series* a, NVGcolor aColor,
                          const Series* b, NVGcolor bColor,
                          const Series* c, NVGcolor cColor,
                          float reference);
};
