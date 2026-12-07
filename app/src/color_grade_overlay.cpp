#include "color_grade_overlay.hpp"

#include "Settings.hpp"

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

    registerAction(
        "hints/back"_i18n, BUTTON_B,
        [this](View*) {
            closeDiscarding();
            return true;
        },
        true);
    registerAction(
        "hints/ok"_i18n, BUTTON_A,
        [this](View*) {
            activateSelected();
            return true;
        },
        true);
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
    Settings::instance().set_brightness(0);
    Settings::instance().set_contrast(100);
    Settings::instance().set_saturation(100);
    Settings::instance().set_gamma(100);
    Settings::instance().set_rgb_r(0);
    Settings::instance().set_rgb_g(0);
    Settings::instance().set_rgb_b(0);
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

void ColorGradeOverlay::nudge(int delta) {
    if (selected >= static_cast<int>(Param::Reset))
        return;
    setCurrentValue(currentValue() + delta);
}

void ColorGradeOverlay::cycleSelection(int step) {
    const int count = static_cast<int>(Param::Count);
    selected = (selected + step + count) % count;
}

void ColorGradeOverlay::activateSelected() {
    if (selected == static_cast<int>(Param::Reset)) {
        applyDefaults();
        return;
    }
    if (selected == static_cast<int>(Param::Save)) {
        closeSaving();
    }
}

void ColorGradeOverlay::closeDiscarding() {
    restoreSnapshot();
    dismiss();
}

void ColorGradeOverlay::closeSaving() {
    Settings::instance().save();
    dirty = false;
    dismiss();
}

void ColorGradeOverlay::pollInput() {
    const auto& state = Application::getControllerState();

    auto edge = [](bool down, bool& held) {
        const bool pressed = down && !held;
        held = down;
        return pressed;
    };

    if (edge(state.buttons[BUTTON_LB] || state.buttons[BUTTON_LT], heldL))
        cycleSelection(-1);
    if (edge(state.buttons[BUTTON_RB] || state.buttons[BUTTON_RT], heldR))
        cycleSelection(1);

    if (edge(state.buttons[BUTTON_NAV_LEFT], heldLeft))
        nudge(-1);
    if (edge(state.buttons[BUTTON_NAV_RIGHT], heldRight))
        nudge(1);
    if (edge(state.buttons[BUTTON_NAV_UP], heldUp))
        nudge(5);
    if (edge(state.buttons[BUTTON_NAV_DOWN], heldDown))
        nudge(-5);
}

void ColorGradeOverlay::draw(NVGcontext* vg, float x, float y, float width,
                             float height, Style style, FrameContext* ctx) {
    pollInput();

    const float panelW = 320.0f;
    const float rowH = 26.0f;
    const float pad = 14.0f;
    const int sliderRows = 7;
    const int buttonRows = 2;
    const float panelH = pad * 2 + rowH * (sliderRows + buttonRows) + 36.0f;
    const float panelX = x + 16.0f;
    const float panelY = y + height - panelH - 16.0f;

    nvgFontFaceId(vg, Application::getFont(FONT_REGULAR));
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);

    auto drawRow = [&](int index, float rowY, const std::string& label,
                       const std::string& value, bool isButton) {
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

        if (!isButton) {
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
            nvgText(vg, panelX + panelW - pad + 1, rowY + 1, value.c_str(),
                    nullptr);
            nvgFontBlur(vg, 0);
            nvgFillColor(vg, nvgRGBA(255, 255, 255, on ? 255 : 210));
            nvgText(vg, panelX + panelW - pad, rowY, value.c_str(), nullptr);
            nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
        }
    };

    float rowY = panelY + pad + rowH * 0.5f;
    drawRow(0, rowY, "tweaks/brightness"_i18n,
            formatSigned(Settings::instance().brightness()), false);
    rowY += rowH;
    drawRow(1, rowY, "tweaks/contrast"_i18n,
            formatPercent(Settings::instance().contrast()), false);
    rowY += rowH;
    drawRow(2, rowY, "tweaks/saturation"_i18n,
            formatPercent(Settings::instance().saturation()), false);
    rowY += rowH;
    drawRow(3, rowY, "tweaks/gamma"_i18n,
            formatPercent(Settings::instance().gamma()), false);
    rowY += rowH;
    drawRow(4, rowY, "tweaks/rgb_r"_i18n,
            formatSigned(Settings::instance().rgb_r()), false);
    rowY += rowH;
    drawRow(5, rowY, "tweaks/rgb_g"_i18n,
            formatSigned(Settings::instance().rgb_g()), false);
    rowY += rowH;
    drawRow(6, rowY, "tweaks/rgb_b"_i18n,
            formatSigned(Settings::instance().rgb_b()), false);
    rowY += rowH;
    drawRow(7, rowY, "tweaks/color_reset"_i18n, "", true);
    rowY += rowH;
    drawRow(8, rowY, "tweaks/color_save"_i18n, "", true);

    nvgFontSize(vg, 12);
    nvgFontBlur(vg, 2.0f);
    nvgFillColor(vg, nvgRGBA(0, 0, 0, 160));
    nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);
    nvgText(vg, panelX + pad + 1, panelY + panelH - 21,
            "L/R  ·  ↔±1  ·  ↕±5  ·  A  ·  B", nullptr);
    nvgFontBlur(vg, 0);
    nvgFillColor(vg, nvgRGBA(220, 220, 220, 200));
    nvgText(vg, panelX + pad, panelY + panelH - 22,
            "L/R  ·  ↔±1  ·  ↕±5  ·  A  ·  B", nullptr);

    (void)streamView;
    (void)dirty;
    Box::draw(vg, x, y, width, height, style, ctx);
}
