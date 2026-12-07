//
//  color_grade_overlay.hpp
//  Moonlight
//
//  Live color-grade panel over the stream (bottom-left, game stays visible).
//

#pragma once

#include "streaming_view.hpp"
#include <borealis.hpp>

class ColorGradeOverlay : public brls::Box {
  public:
    explicit ColorGradeOverlay(StreamingView* streamView);
    ~ColorGradeOverlay() override;

    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;
    void onFocusGained() override;
    bool isTranslucent() override { return true; }

  private:
    enum class Param : int {
        Brightness = 0,
        Contrast,
        Saturation,
        Gamma,
        Red,
        Green,
        Blue,
        Reset,
        Save,
        Count
    };

    StreamingView* streamView = nullptr;
    int selected = 0;
    bool dirty = false;

    int snapBrightness = 0;
    int snapContrast = 100;
    int snapSaturation = 100;
    int snapGamma = 100;
    int snapRgbR = 0;
    int snapRgbG = 0;
    int snapRgbB = 0;

    // Edge-trigger for d-pad / shoulders (avoid auto-repeat floods).
    bool heldLeft = false;
    bool heldRight = false;
    bool heldUp = false;
    bool heldDown = false;
    bool heldL = false;
    bool heldR = false;

    void captureSnapshot();
    void restoreSnapshot();
    void applyDefaults();
    void nudge(int delta);
    void cycleSelection(int step);
    void activateSelected();
    void closeDiscarding();
    void closeSaving();
    void pollInput();
    int currentValue() const;
    void setCurrentValue(int value);
    bool isBipolarParam(int index) const;
};
