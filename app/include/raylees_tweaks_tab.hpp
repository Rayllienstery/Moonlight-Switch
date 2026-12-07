//
//  raylees_tweaks_tab.hpp
//  Moonlight
//

#pragma once

#include <borealis.hpp>

class RayleesTweaksTab : public brls::Box {
  public:
    RayleesTweaksTab();
    ~RayleesTweaksTab();

    static brls::View* create();

  private:
    void refreshMultimediaOpacityVisibility();
    void bindColorGradeControls();

    int hostIndex = 0;
    BRLS_BIND(brls::SelectorCell, frameQueue, "frame_queue");
    BRLS_BIND(brls::BooleanCell, multimediaKeyboard, "multimedia_keyboard");
    BRLS_BIND(brls::Header, multimediaOpacityHeader,
              "multimedia_keyboard_opacity_header");
    BRLS_BIND(brls::Slider, multimediaOpacitySlider,
              "multimedia_keyboard_opacity");
    BRLS_BIND(brls::BooleanCell, stabilityInfo, "stability_info");
    BRLS_BIND(brls::SelectorCell, mouseLShortcut, "mouse_l_shortcut");
    BRLS_BIND(brls::Header, brightnessHeader, "brightness_header");
    BRLS_BIND(brls::Slider, brightnessSlider, "brightness");
    BRLS_BIND(brls::Header, contrastHeader, "contrast_header");
    BRLS_BIND(brls::Slider, contrastSlider, "contrast");
    BRLS_BIND(brls::Header, saturationHeader, "saturation_header");
    BRLS_BIND(brls::Slider, saturationSlider, "saturation");
    BRLS_BIND(brls::Header, gammaHeader, "gamma_header");
    BRLS_BIND(brls::Slider, gammaSlider, "gamma");
    BRLS_BIND(brls::Header, rgbRHeader, "rgb_r_header");
    BRLS_BIND(brls::Slider, rgbRSlider, "rgb_r");
    BRLS_BIND(brls::Header, rgbGHeader, "rgb_g_header");
    BRLS_BIND(brls::Slider, rgbGSlider, "rgb_g");
    BRLS_BIND(brls::Header, rgbBHeader, "rgb_b_header");
    BRLS_BIND(brls::Slider, rgbBSlider, "rgb_b");
    BRLS_BIND(brls::SelectorCell, linkHost, "link_host");
    BRLS_BIND(brls::DetailCell, linkTest, "link_test");
};
