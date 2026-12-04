#include "stability_hud.hpp"

#include "stream_latency_probe.hpp"

#include <Limelight.h>
#include <borealis.hpp>
#include <fmt/core.h>

#include <algorithm>
#include <cmath>

void StabilityHud::Series::push(float value) {
    values[next] = value;
    next = (next + 1) % kHistory;
    if (count < kHistory)
        count++;
}

float StabilityHud::Series::latest() const {
    if (count == 0)
        return 0.0f;
    const size_t idx = (next + kHistory - 1) % kHistory;
    return values[idx];
}

float StabilityHud::Series::maxAbs() const {
    float peak = 0.0f;
    for (size_t i = 0; i < count; i++) {
        const size_t idx = (next + kHistory - count + i) % kHistory;
        peak = std::max(peak, std::fabs(values[idx]));
    }
    return peak;
}

void StabilityHud::reset() {
    hostFps = {};
    receivedFps = {};
    renderedFps = {};
    downMbps = {};
    rttMs = {};
    jitterMs = {};
    dropRate = {};
    inputMs = {};
    pictureMs = {};
    lastDropped = 0;
    haveDroppedBaseline = false;
    resolutionText.clear();
    lastSample = {};
}

StabilityHud::Health StabilityHud::fpsHealth(float host, float received,
                                             float target) {
    // Requested FPS met (or only 1 below) is always fine — e.g. 59 at 60.
    if (target > 0.0f && received + 0.5f >= target - 1.0f)
        return Health::Ok;

    // Spread vs host: ≤3% ok, ≤10% yellow, else red.
    if (host > 1.0f) {
        const float spread = (host - received) / host;
        if (spread <= 0.03f)
            return Health::Ok;
        if (spread <= 0.10f)
            return Health::Warn;
        return Health::Bad;
    }

    if (target > 1.0f) {
        const float spread = (target - received) / target;
        if (spread <= 0.03f)
            return Health::Ok;
        if (spread <= 0.10f)
            return Health::Warn;
        return Health::Bad;
    }
    return Health::Ok;
}

StabilityHud::Health StabilityHud::downHealth() {
    // Cap (max Mb/s) is a ceiling, not a goal. Desktop can be fine at ~1 Mb/s.
    return Health::Ok;
}

StabilityHud::Health StabilityHud::rttHealth(float rtt) {
    if (rtt > 80.0f)
        return Health::Bad;
    if (rtt > 40.0f)
        return Health::Warn;
    return Health::Ok;
}

StabilityHud::Health StabilityHud::jitterHealth(float jitter) {
    if (jitter > 25.0f)
        return Health::Bad;
    if (jitter > 10.0f)
        return Health::Warn;
    return Health::Ok;
}

StabilityHud::Health StabilityHud::dropHealth(float dropsPerSec) {
    if (dropsPerSec >= 2.0f)
        return Health::Bad;
    if (dropsPerSec > 0.05f)
        return Health::Warn;
    return Health::Ok;
}

StabilityHud::Health StabilityHud::latencyHealth(float input, float picture) {
    if (input > 40.0f || picture > 80.0f)
        return Health::Bad;
    if (input > 20.0f || picture > 40.0f)
        return Health::Warn;
    return Health::Ok;
}

NVGcolor StabilityHud::healthFill(Health health) {
    switch (health) {
    case Health::Bad:
        return nvgRGBA(160, 20, 20, 170);
    case Health::Warn:
        return nvgRGBA(160, 120, 10, 160);
    case Health::Ok:
    default:
        return nvgRGBA(0, 0, 0, 150);
    }
}

void StabilityHud::sample(const SessionStats& stats, int targetFpsValue,
                          int bitrateKbps, int resolutionLabel) {
    const auto now = std::chrono::steady_clock::now();
    if (lastSample.time_since_epoch().count() != 0 &&
        now - lastSample < std::chrono::milliseconds(250))
        return;
    float dt = 0.25f;
    if (lastSample.time_since_epoch().count() != 0) {
        dt = std::chrono::duration<float>(now - lastSample).count();
        if (dt < 0.05f)
            dt = 0.05f;
    }
    lastSample = now;

    targetFps = targetFpsValue > 0 ? static_cast<float>(targetFpsValue) : 60.0f;
    targetMbps = bitrateKbps > 0 ? bitrateKbps / 1000.0f : 10.0f;

    if (resolutionLabel >= 1000)
        resolutionText = fmt::format("{}p", resolutionLabel);
    else if (resolutionLabel > 0)
        resolutionText = fmt::format("{}p", resolutionLabel);
    else
        resolutionText = "?";

    const auto& decode = stats.video_decode_stats;
    const auto& render = stats.video_render_stats;

    hostFps.push(decode.current_host_fps);
    receivedFps.push(decode.current_received_fps);
    renderedFps.push(render.rendered_fps);

    float mbps = decode.current_received_mbps;
    if (mbps <= 0.0f && decode.current_received_fps > 0.0f && targetFps > 0.0f)
        mbps = targetMbps * (decode.current_received_fps / targetFps);
    downMbps.push(mbps);

    uint32_t rtt = 0;
    uint32_t variance = 0;
    if (LiGetEstimatedRttInfo(&rtt, &variance)) {
        rttMs.push(static_cast<float>(rtt));
        jitterMs.push(static_cast<float>(variance));
    } else {
        rttMs.push(rttMs.latest());
        jitterMs.push(jitterMs.latest());
    }

    const uint32_t dropped = decode.network_dropped_frames;
    if (!haveDroppedBaseline) {
        lastDropped = dropped;
        haveDroppedBaseline = true;
        dropRate.push(0.0f);
    } else {
        const float delta = static_cast<float>(dropped - lastDropped);
        lastDropped = dropped;
        dropRate.push(delta / dt);
    }

    auto& probe = StreamLatencyProbe::instance();
    probe.sampleInputPath();
    inputMs.push(probe.inputMs());
    pictureMs.push(probe.pictureMs());
}

void StabilityHud::drawPanel(NVGcontext* vg, float x, float y, float w, float h,
                             const char* title, Health health, const Series* a,
                             NVGcolor aColor, const Series* b, NVGcolor bColor,
                             const Series* c, NVGcolor cColor, float reference) {
    nvgBeginPath(vg);
    nvgRoundedRect(vg, x, y, w, h, 4);
    nvgFillColor(vg, healthFill(health));
    nvgFill(vg);

    nvgFontFaceId(vg, brls::Application::getFont(brls::FONT_REGULAR));
    nvgFontSize(vg, 10);
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgFillColor(vg, nvgRGBA(230, 230, 230, 230));
    nvgText(vg, x + 4, y + 2, title, nullptr);

    const float left = x + 4;
    const float right = x + w - 4;
    const float top = y + 15;
    const float bottom = y + h - 3;
    if (right <= left + 2 || bottom <= top + 2)
        return;

    float peak = reference > 0 ? reference : 1.0f;
    auto bump = [&](const Series* s) {
        if (s && s->count > 0)
            peak = std::max(peak, s->maxAbs());
    };
    bump(a);
    bump(b);
    bump(c);
    peak *= 1.15f;
    if (peak < 1.0f)
        peak = 1.0f;

    auto mapY = [&](float sample) {
        const float t = std::clamp(sample / peak, 0.0f, 1.0f);
        return bottom - t * (bottom - top);
    };

    if (reference > 0.0f) {
        nvgBeginPath(vg);
        nvgMoveTo(vg, left, mapY(reference));
        nvgLineTo(vg, right, mapY(reference));
        nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 55));
        nvgStrokeWidth(vg, 1);
        nvgStroke(vg);
    }

    auto strokeSeries = [&](const Series* s, NVGcolor color) {
        if (!s || s->count < 2)
            return;
        nvgBeginPath(vg);
        for (size_t i = 0; i < s->count; i++) {
            const size_t idx = (s->next + kHistory - s->count + i) % kHistory;
            const float px =
                left + (right - left) * static_cast<float>(i) /
                           static_cast<float>(s->count - 1);
            const float py = mapY(s->values[idx]);
            if (i == 0)
                nvgMoveTo(vg, px, py);
            else
                nvgLineTo(vg, px, py);
        }
        nvgStrokeColor(vg, color);
        nvgStrokeWidth(vg, 1.5f);
        nvgStroke(vg);
    };

    strokeSeries(a, aColor);
    strokeSeries(b, bColor);
    strokeSeries(c, cColor);
}

void StabilityHud::draw(NVGcontext* vg, float x, float y, float width) const {
    if (width < 200)
        return;

    const float pad = 4.0f;
    const float labelW = 48.0f;
    const float gap = 3.0f;
    const float usable = width - pad * 2 - labelW;
    const float panelW = (usable - gap * 4) / 5.0f;
    if (panelW < 36)
        return;

    float cursor = x + pad;

    nvgBeginPath(vg);
    nvgRoundedRect(vg, cursor, y + pad, labelW, kHeight - pad * 2, 4);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 150));
    nvgFill(vg);
    nvgFontFaceId(vg, brls::Application::getFont(brls::FONT_REGULAR));
    nvgFontSize(vg, 12);
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
    nvgFillColor(vg, nvgRGBA(0, 255, 120, 255));
    nvgText(vg, cursor + labelW * 0.5f, y + kHeight * 0.5f,
            resolutionText.empty() ? "?" : resolutionText.c_str(), nullptr);
    cursor += labelW + gap;

    const Health fpsH =
        fpsHealth(hostFps.latest(), receivedFps.latest(), targetFps);
    const std::string fpsTitle = fmt::format(
        "Host {:.0f} · Client {:.0f}", hostFps.latest(), receivedFps.latest());
    drawPanel(vg, cursor, y + pad, panelW, kHeight - pad * 2, fpsTitle.c_str(),
              fpsH, &hostFps, nvgRGB(80, 200, 255), &receivedFps,
              nvgRGB(255, 140, 80), &renderedFps, nvgRGB(120, 255, 140),
              targetFps);
    cursor += panelW + gap;

    const Health downH = downHealth();
    const std::string mbTitle =
        fmt::format("max {:.0f} now {:.0f} Mb/s", targetMbps, downMbps.latest());
    drawPanel(vg, cursor, y + pad, panelW, kHeight - pad * 2, mbTitle.c_str(),
              downH, &downMbps, nvgRGB(120, 220, 255), nullptr, nvgRGB(0, 0, 0),
              nullptr, nvgRGB(0, 0, 0), targetMbps);
    cursor += panelW + gap;

    // RTT/Jit on the control peer (ms). True UL Mbps is not exposed.
    const Health rttH = rttHealth(rttMs.latest());
    const Health jitH = jitterHealth(jitterMs.latest());
    const Health pathH = (rttH == Health::Bad || jitH == Health::Bad) ? Health::Bad
                         : (rttH == Health::Warn || jitH == Health::Warn)
                               ? Health::Warn
                               : Health::Ok;
    const std::string rttTitle =
        fmt::format("RTT {:.0f} · Jit {:.0f} ms", rttMs.latest(),
                    jitterMs.latest());
    drawPanel(vg, cursor, y + pad, panelW, kHeight - pad * 2, rttTitle.c_str(),
              pathH, &rttMs, nvgRGB(255, 196, 80), &jitterMs, nvgRGB(255, 90, 160),
              nullptr, nvgRGB(0, 0, 0), 40.0f);
    cursor += panelW + gap;

    const Health dropH = dropHealth(dropRate.latest());
    const std::string dropTitle =
        fmt::format("Drop {:.1f}/s", dropRate.latest());
    drawPanel(vg, cursor, y + pad, panelW, kHeight - pad * 2, dropTitle.c_str(),
              dropH, &dropRate, nvgRGB(255, 90, 90), nullptr, nvgRGB(0, 0, 0),
              nullptr, nvgRGB(0, 0, 0), 2.0f);
    cursor += panelW + gap;

    // GPad Ping = gamepad→PC one-way. Pic Ping = Sunshine capture→draw.
    const std::string latTitle = fmt::format(
        "GPad Ping {:.2f} | Pic Ping {:.2f} | ms", inputMs.latest(),
        pictureMs.latest());
    const Health latH =
        latencyHealth(inputMs.latest(), pictureMs.latest());
    drawPanel(vg, cursor, y + pad, panelW, kHeight - pad * 2, latTitle.c_str(),
              latH, &inputMs, nvgRGB(120, 255, 200), &pictureMs,
              nvgRGB(255, 170, 70), nullptr, nvgRGB(0, 0, 0), 40.0f);
}
