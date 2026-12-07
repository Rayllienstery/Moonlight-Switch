//
//  keyboard_toolbar_view.hpp
//  Moonlight
//
//  Tap-only Windows shortcut strip for mouse-input mode (bottom of screen).
//

#pragma once

#include "mouse_mode_input_policy.hpp"
#include <Limelight.h>
#include <borealis.hpp>
#include <functional>
#include <string>

class KeyboardToolbarButton : public brls::Box {
  public:
    KeyboardToolbarButton(const std::string& title, short keyCode,
                          char modifiers = 0);
    KeyboardToolbarButton(const std::string& title,
                          std::function<void()> action, bool icon = false);

    void setLatched(bool latched);
    [[nodiscard]] bool isLatched() const { return latched; }

  private:
    void setup(const std::string& title, bool icon = false);
    void refreshChrome();
    std::function<void()> action;
    brls::Label* label = nullptr;
    bool latched = false;
};

class KeyboardToolbarView : public brls::Box {
  public:
    KeyboardToolbarView();
    void applyOpacityFromSettings();

    // Sticky Alt: held until toggled off. AltTab / L leave Alt latched.
    void setAltHeld(bool held);
    void toggleAlt();
    void performAltTab();
    void performWinTab();
    [[nodiscard]] bool isAltHeld() const { return stickyAlt.isHeld(); }
    void releaseAlt();

  private:
    void applyHeld(bool held);
    KeyboardToolbarButton* altButton = nullptr;
    moonlight::StickyAltPolicy stickyAlt;
};
