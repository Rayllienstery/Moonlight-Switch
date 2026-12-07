#include "color_grade_overlay.hpp"

#include "Settings.hpp"

#include <borealis/views/hint.hpp>
#include <algorithm>

using namespace brls;
using namespace brls::literals;

namespace {

std::string formatSigned(int value) {
    if (value > 0)
        return "+" + std::to_string(value);
    return std::to_string(value);
}

std::string formatPercent(int value) { return std::to_string(value) + "%"; }

} // namespace

ColorGradeOverlay::ColorGradeOverlay(StreamingView* streamView)
    : streamView(streamView) {
    setFocusable(true);
    setHideHighlightBackground(true);
    setHideHighlightBorder(true);
    captureSnapshot();

    // B = exit (keep live values). A = reset defaults.
    registerAction(
        "hints/back"_i18n, BUTTON_B,
        [this](View*) {
            closeKeeping();
            return true;
        },
        true);
    registerAction(
        "tweaks/color_reset"_i18n, BUTTON_A,
        [this](View*) {
            applyDefaults();
            return true;
        },
        true);

    // L/R change which parameter is selected (not D-pad — stream UI steals it).
    registerAction(
        "", BUTTON_LB,
        [this](View*) {
            cycleSelection(-1);
            return true;
        },
        true, true);
    registerAction(
        "", BUTTON_RB,
        [this](View*) {
            cycleSelection(1);
            return true;
        },
        true, true);

    // D-pad only via BUTTON_* — NAV_* mirrors the same press on Switch and
    // would double every nudge (1→2, 5→10).
    registerAction(
        "", BUTTON_LEFT,
        [this](View*) {
            nudge(-1);
            return true;
        },
        true, true);
    registerAction(
        "", BUTTON_RIGHT,
        [this](View*) {
            nudge(1);
            return true;
        },
        true, true);
    registerAction(
        "", BUTTON_UP,
        [this](View*) {
            nudge(5);
            return true;
        },
        true, true);
    registerAction(
        "", BUTTON_DOWN,
        [this](View*) {
            nudge(-5);
            return true;
        },
        true, true);
}

ColorGradeOverlay::~ColorGradeOverlay() = default;

void ColorGradeOverlay::onFocusGained() {
    Box::onFocusGained();
    Application::giveFocus(this);
}

void ColorGradeOverlay::captureSnapshot() {
    snapBrightness = Settings::instance().brightness();
    snapContrast = Settings::instance().contrast();
    snapSaturation = Settings::instance().saturation();
    snapGamma = Settings::instance().gamma();
    snapRgbR = Settings::instance().rgb_r();
    snapRgbG = Settings::instance().rgb_g();
    snapRgbB = Settings::instance().rgb_b();
    dirty = false;
}

void ColorGradeOverlay::restoreSnapshot() {
    Settings::instance().set_brightness(snapBrightness);
    Settings::instance().set_contrast(snapContrast);
    Settings::instance().set_saturation(snapSaturation);
    Settings::instance().set_gamma(snapGamma);
    Settings::instance().set_rgb_r(snapRgbR);
    Settings::instance().set_rgb_g(snapRgbG);
    Settings::instance().set_rgb_b(snapRgbB);
}

void ColorGradeOverlay::applyDefaults() {
    // A resets only the focused slider, not the whole grade.
    switch (static_cast<Param>(selected)) {
    case Param::Brightness:
        Settings::instance().set_brightness(0);
        break;
    case Param::Contrast:
        Settings::instance().set_contrast(100);
        break;
    case Param::Saturation:
        Settings::instance().set_saturation(100);
        break;
    case Param::Gamma:
        Settings::instance().set_gamma(100);
        break;
    case Param::Red:
        Settings::instance().set_rgb_r(0);
        break;
    case Param::Green:
        Settings::instance().set_rgb_g(0);
        break;
    case Param::Blue:
        Settings::instance().set_rgb_b(0);
        break;
    default:
        return;
    }
    dirty = true;
}

bool ColorGradeOverlay::isBipolarParam(int index) const {
    switch (static_cast<Param>(index)) {
    case Param::Brightness:
    case Param::Red:
    case Param::Green:
    case Param::Blue:
        return true;
    default:
        return false;
    }
}

int ColorGradeOverlay::currentValue() const {
    switch (static_cast<Param>(selected)) {
    case Param::Brightness:
        return Settings::instance().brightness();
    case Param::Contrast:
        return Settings::instance().contrast();
    case Param::Saturation:
        return Settings::instance().saturation();
    case Param::Gamma:
        return Settings::instance().gamma();
    case Param::Red:
        return Settings::instance().rgb_r();
    case Param::Green:
        return Settings::instance().rgb_g();
    case Param::Blue:
        return Settings::instance().rgb_b();
    default:
        return 0;
    }
}

void ColorGradeOverlay::setCurrentValue(int value) {
    switch (static_cast<Param>(selected)) {
    case Param::Brightness:
        Settings::instance().set_brightness(value);
        break;
    case Param::Contrast:
        Settings::instance().set_contrast(value);
        break;
    case Param::Saturation:
        Settings::instance().set_saturation(value);
        break;
    case Param::Gamma:
        Settings::instance().set_gamma(value);
        break;
    case Param::Red:
        Settings::instance().set_rgb_r(value);
        break;
    case Param::Green:
        Settings::instance().set_rgb_g(value);
        break;
    case Param::Blue:
        Settings::instance().set_rgb_b(value);
        break;
    default:
        return;
    }
    dirty = true;
}

void ColorGradeOverlay::nudge(int delta) { setCurrentValue(currentValue() + delta); }

void ColorGradeOverlay::cycleSelection(int step) {
    const int count = static_cast<int>(Param::Count);
    selected = (selected + step + count) % count;
}

void ColorGradeOverlay::closeKeeping() {
    Settings::instance().save();
    dirty = false;
    // Pushed as a bare Activity (no AppletFrame) — View::dismiss() is a no-op.
    Application::popActivity(TransitionAnimation::NONE);
}

void ColorGradeOverlay::drawLegend(NVGcontext* vg, float x, float y, float width,
                                   float height) {
    const std::string line1 =
        Hint::getKeyIcon(BUTTON_LB) + "/" + Hint::getKeyIcon(BUTTON_RB) +
        "  param";
    const std::string line2 =
        Hint::getKeyIcon(BUTTON_LEFT) + Hint::getKeyIcon(BUTTON_RIGHT) +
        "  ±1   " + Hint::getKeyIcon(BUTTON_UP) +
        Hint::getKeyIcon(BUTTON_DOWN) + "  ±5";
    const std::string line3 =
        Hint::getKeyIcon(BUTTON_A) + "  " + "tweaks/color_reset"_i18n +
        "   " + Hint::getKeyIcon(BUTTON_B) + "  " + "hints/back"_i18n;

    nvgFontFaceId(vg, Application::getFont(FONT_REGULAR));
    nvgFontSize(vg, 14);

    float bounds[4];
    float maxW = 0.0f;
    for (const auto& line : {line1, line2, line3}) {
        nvgTextBounds(vg, 0, 0, line.c_str(), nullptr, bounds);
        maxW = std::max(maxW, bounds[2] - bounds[0]);
    }

    const float lineH = 18.0f;
    const float padX = 14.0f;
    const float padY = 12.0f;
    const float boxW = maxW + padX * 2;
    const float boxH = lineH * 3 + padY * 2;
    const float boxX = x + width - boxW - 16.0f;
    const float boxY = y + height - boxH - 16.0f;

    nvgBeginPath(vg);
    nvgRoundedRect(vg, boxX, boxY, boxW, boxH, 8);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 200));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, boxX, boxY, boxW, boxH, 8);
    nvgStrokeWidth(vg, 1.0f);
    nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 40));
    nvgStroke(vg);

    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    const float textX = boxX + padX;
    float rowY = boxY + padY + lineH * 0.5f;
    for (const auto& line : {line1, line2, line3}) {
        nvgFillColor(vg, nvgRGBA(235, 235, 235, 240));
        nvgText(vg, textX, rowY, line.c_str(), nullptr);
        rowY += lineH;
    }
}

void ColorGradeOverlay::draw(NVGcontext* vg, float x, float y, float width,
                             float height, Style style, FrameContext* ctx) {
    const float panelW = 320.0f;
    const float rowH = 28.0f;
    const float pad = 14.0f;
    const int sliderRows = static_cast<int>(Param::Count);
    const float panelH = pad * 2 + rowH * sliderRows;
    const float panelX = x + 16.0f;
    const float panelY = y + height - panelH - 16.0f;

    nvgBeginPath(vg);
    nvgRoundedRect(vg, panelX, panelY, panelW, panelH, 10);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 200));
    nvgFill(vg);
    nvgBeginPath(vg);
    nvgRoundedRect(vg, panelX, panelY, panelW, panelH, 10);
    nvgStrokeWidth(vg, 1.0f);
    nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 40));
    nvgStroke(vg);

    nvgFontFaceId(vg, Application::getFont(FONT_REGULAR));
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

    auto drawRow = [&](int index, float rowY, const std::string& label,
                       const std::string& value) {
        const bool on = selected == index;
        if (on) {
            nvgBeginPath(vg);
            nvgRoundedRect(vg, panelX + 2, rowY - rowH * 0.5f + 2, panelW - 4,
                           rowH - 4, 4);
            nvgFillColor(vg, nvgRGBA(0, 0, 0, 90));
            nvgFill(vg);
            nvgBeginPath(vg);
            nvgRoundedRect(vg, panelX + 2, rowY - rowH * 0.5f + 2, panelW - 4,
                           rowH - 4, 4);
            nvgStrokeWidth(vg, 1.5f);
            nvgStrokeColor(vg, nvgRGBA(255, 255, 255, 160));
            nvgStroke(vg);
        }

        nvgFontSize(vg, 15);
        nvgFontBlur(vg, 2.5f);
        nvgFillColor(vg, nvgRGBA(0, 0, 0, 180));
        nvgText(vg, panelX + pad + 1, rowY + 1, label.c_str(), nullptr);
        nvgFontBlur(vg, 0);
        nvgFillColor(vg, nvgRGBA(255, 255, 255, on ? 255 : 210));
        nvgText(vg, panelX + pad, rowY, label.c_str(), nullptr);

        const float trackX = panelX + pad;
        const float trackY = rowY + 9;
        const float trackW = panelW - pad * 2 - 56;
        nvgBeginPath(vg);
        nvgRect(vg, trackX, trackY, trackW, 2);
        nvgFillColor(vg, nvgRGBA(0, 0, 0, 120));
        nvgFill(vg);
        nvgBeginPath(vg);
        nvgRect(vg, trackX, trackY, trackW, 2);
        nvgFillColor(vg, nvgRGBA(255, 255, 255, 55));
        nvgFill(vg);

        int raw = 0;
        switch (static_cast<Param>(index)) {
        case Param::Brightness:
            raw = Settings::instance().brightness();
            break;
        case Param::Contrast:
            raw = Settings::instance().contrast();
            break;
        case Param::Saturation:
            raw = Settings::instance().saturation();
            break;
        case Param::Gamma:
            raw = Settings::instance().gamma();
            break;
        case Param::Red:
            raw = Settings::instance().rgb_r();
            break;
        case Param::Green:
            raw = Settings::instance().rgb_g();
            break;
        case Param::Blue:
            raw = Settings::instance().rgb_b();
            break;
        default:
            break;
        }
        float t = isBipolarParam(index) ? (raw + 100) / 200.0f : raw / 200.0f;
        t = std::clamp(t, 0.0f, 1.0f);

        NVGcolor fill = nvgRGBA(120, 220, 255, on ? 240 : 170);
        if (index == static_cast<int>(Param::Red))
            fill = nvgRGBA(255, 110, 110, on ? 240 : 170);
        else if (index == static_cast<int>(Param::Green))
            fill = nvgRGBA(110, 220, 120, on ? 240 : 170);
        else if (index == static_cast<int>(Param::Blue))
            fill = nvgRGBA(110, 150, 255, on ? 240 : 170);

        nvgBeginPath(vg);
        nvgRect(vg, trackX, trackY, trackW * t, 2);
        nvgFillColor(vg, fill);
        nvgFill(vg);

        nvgTextAlign(vg, NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
        nvgFontBlur(vg, 2.5f);
        nvgFillColor(vg, nvgRGBA(0, 0, 0, 180));
        nvgText(vg, panelX + panelW - pad + 1, rowY + 1, value.c_str(), nullptr);
        nvgFontBlur(vg, 0);
        nvgFillColor(vg, nvgRGBA(255, 255, 255, on ? 255 : 210));
        nvgText(vg, panelX + panelW - pad, rowY, value.c_str(), nullptr);
        nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
    };

    float rowY = panelY + pad + rowH * 0.5f;
    drawRow(0, rowY, "tweaks/brightness"_i18n,
            formatSigned(Settings::instance().brightness()));
    rowY += rowH;
    drawRow(1, rowY, "tweaks/contrast"_i18n,
            formatPercent(Settings::instance().contrast()));
    rowY += rowH;
    drawRow(2, rowY, "tweaks/saturation"_i18n,
            formatPercent(Settings::instance().saturation()));
    rowY += rowH;
    drawRow(3, rowY, "tweaks/gamma"_i18n,
            formatPercent(Settings::instance().gamma()));
    rowY += rowH;
    drawRow(4, rowY, "tweaks/rgb_r"_i18n,
            formatSigned(Settings::instance().rgb_r()));
    rowY += rowH;
    drawRow(5, rowY, "tweaks/rgb_g"_i18n,
            formatSigned(Settings::instance().rgb_g()));
    rowY += rowH;
    drawRow(6, rowY, "tweaks/rgb_b"_i18n,
            formatSigned(Settings::instance().rgb_b()));

    drawLegend(vg, x, y, width, height);

    (void)streamView;
    (void)dirty;
    Box::draw(vg, x, y, width, height, style, ctx);
}
