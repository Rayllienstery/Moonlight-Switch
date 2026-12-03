//
//  mouse_mode_input_policy.hpp
//  Moonlight
//
//  Pure mouse-mode rules (sticky Alt, when to rebuild UI). No Borealis /
//  Limelight — host unit tests link this directly.
//

#pragma once

namespace moonlight {

enum class MouseModeEvent {
    AltTab,
    ToggleAlt,
    LeftMousePress,
    Enter,
    OpenKeyboard,
    CloseKeyboard,
};

// Sticky Alt behavior for mouse-input mode:
// - AltTab / ToggleAlt can latch Alt
// - Left click, Enter, and opening the full keyboard release it
struct StickyAltResult {
    bool changed = false;
    bool held = false;
    bool shouldPulseTab = false;
    // Opening/closing the Borealis keyboard must not mutate focus/actions
    // inside the gamepad action callback — defer one frame.
    bool shouldDeferUiRebuild = false;
};

class StickyAltPolicy {
  public:
    [[nodiscard]] bool isHeld() const { return held_; }

    StickyAltResult onEvent(MouseModeEvent event) {
        StickyAltResult result;
        result.held = held_;

        switch (event) {
        case MouseModeEvent::AltTab:
            result.shouldPulseTab = true;
            if (!held_) {
                held_ = true;
                result.changed = true;
            }
            result.held = held_;
            break;

        case MouseModeEvent::ToggleAlt:
            held_ = !held_;
            result.changed = true;
            result.held = held_;
            break;

        case MouseModeEvent::LeftMousePress:
        case MouseModeEvent::Enter:
            if (held_) {
                held_ = false;
                result.changed = true;
            }
            result.held = held_;
            break;

        case MouseModeEvent::OpenKeyboard:
            if (held_) {
                held_ = false;
                result.changed = true;
            }
            result.held = held_;
            result.shouldDeferUiRebuild = true;
            break;

        case MouseModeEvent::CloseKeyboard:
            result.shouldDeferUiRebuild = true;
            break;
        }

        return result;
    }

    void forceRelease() { held_ = false; }

    // Direct set used by UI chrome sync; returns whether the value changed.
    bool setHeld(bool held) {
        if (held_ == held)
            return false;
        held_ = held;
        return true;
    }

  private:
    bool held_ = false;
};

// Top hint strip rules for mouse mode.
inline bool mouseModeShowsStickHints() { return false; }
inline bool mouseModeShowsHideHintsAction() { return false; }
inline bool mouseModeHideHintsActionIsHidden() { return true; }

} // namespace moonlight
