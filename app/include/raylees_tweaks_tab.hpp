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

    int hostIndex = 0;
    BRLS_BIND(brls::SelectorCell, frameQueue, "frame_queue");
    BRLS_BIND(brls::BooleanCell, multimediaKeyboard, "multimedia_keyboard");
    BRLS_BIND(brls::Header, multimediaOpacityHeader,
              "multimedia_keyboard_opacity_header");
    BRLS_BIND(brls::Slider, multimediaOpacitySlider,
              "multimedia_keyboard_opacity");
    BRLS_BIND(brls::BooleanCell, stabilityInfo, "stability_info");
    BRLS_BIND(brls::SelectorCell, linkHost, "link_host");
    BRLS_BIND(brls::DetailCell, linkTest, "link_test");
};
