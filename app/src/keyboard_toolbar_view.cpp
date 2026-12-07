//
//  keyboard_toolbar_view.cpp
//  Moonlight
//
//  Tap-only Windows shortcut strip for mouse-input mode (bottom of screen).
//

#include "keyboard_toolbar_view.hpp"
#include "Settings.hpp"

using namespace brls;

namespace {

constexpr short kVkMediaPlayPause = 0xB3;
constexpr short kVkVolumeDown = 0xAE;
constexpr short kVkVolumeUp = 0xAF;
constexpr short kVkVolumeMute = 0xAD;
constexpr short kVkMenu = 0x12;
constexpr short kVkTab = 0x09;
constexpr short kVkKeyC = 0x43;
constexpr short kVkKeyV = 0x56;
constexpr short kVkKeyX = 0x58;
constexpr short kVkKeyZ = 0x5A;
constexpr short kVkKeyA = 0x41;
constexpr short kVkLWin = 0x5B;

constexpr float kButtonHeight = 48.0f;

short normalizedVk(short vk) { return (short)(vk | 0x8000); }

void pulseKey(short vk, char modifiers, char flags = 0) {
    short code = normalizedVk(vk);
    LiSendKeyboardEvent2(code, KEY_ACTION_DOWN, modifiers, flags);
    brls::delay(100, [code, modifiers, flags]() {
        LiSendKeyboardEvent2(code, KEY_ACTION_UP, modifiers, flags);
    });
}

void pulseMediaKey(short vk) { pulseKey(vk, MODIFIER_EXTENDED, 0); }

void pulseWinChord(short vk) {
    short win = normalizedVk(kVkLWin);
    short key = normalizedVk(vk);
    LiSendKeyboardEvent2(win, KEY_ACTION_DOWN, MODIFIER_EXTENDED, 0);
    LiSendKeyboardEvent2(key, KEY_ACTION_DOWN, 0, 0);
    brls::delay(100, [win, key]() {
        LiSendKeyboardEvent2(key, KEY_ACTION_UP, 0, 0);
        LiSendKeyboardEvent2(win, KEY_ACTION_UP, MODIFIER_EXTENDED, 0);
    });
}

void pulseWinTab() { pulseWinChord(kVkTab); }

void pulseWinA() { pulseWinChord(kVkKeyA); }

void pulseTabOnly() {
    short tab = normalizedVk(kVkTab);
    LiSendKeyboardEvent2(tab, KEY_ACTION_DOWN, MODIFIER_ALT, 0);
    brls::delay(80, [tab]() {
        LiSendKeyboardEvent2(tab, KEY_ACTION_UP, MODIFIER_ALT, 0);
    });
}

View* makeDivider() {
    auto* divider = new Box(Axis::COLUMN);
    divider->setWidth(2);
    divider->setHeight(kButtonHeight - 8);
    divider->setBackgroundColor(nvgRGBA(255, 255, 255, 140));
    divider->setMargins(2, 8, 2, 8);
    divider->setFocusable(false);
    return divider;
}

} // namespace

void KeyboardToolbarButton::refreshChrome() {
    if (latched) {
        setBackgroundColor(nvgRGB(230, 230, 230));
        if (label)
            label->setTextColor(nvgRGB(0, 0, 0));
    } else {
        setBackgroundColor(nvgRGB(0, 0, 0));
        if (label)
            label->setTextColor(nvgRGB(255, 255, 255));
    }
}

void KeyboardToolbarButton::setLatched(bool value) {
    latched = value;
    refreshChrome();
}

void KeyboardToolbarButton::setup(const std::string& title, bool icon) {
    setFocusable(false);
    setHideHighlightBackground(true);
    setHideClickAnimation(true);

    setHeight(kButtonHeight);
    setMinWidth(icon ? 48 : 56);
    setGrow(1.0f);
    setMargins(2, 2, 2, 2);

    setAlignItems(AlignItems::CENTER);
    setJustifyContent(JustifyContent::CENTER);
    setCornerRadius(6);

    label = new Label();
    label->setHorizontalAlign(HorizontalAlign::CENTER);
    label->setVerticalAlign(VerticalAlign::CENTER);
    // Icon glyphs must use Material directly: Switch NintendoExt steals E0xx
    // via the regular-font fallback chain (settings E8xx still reached Material).
    if (icon) {
        label->setFontSize(26.f);
        const int material = Application::getFont(FONT_MATERIAL_ICONS);
        if (material != FONT_INVALID)
            label->setFont(material);
    } else {
        label->setFontSize(15.f);
    }
    label->setText(title);
    addView(label);
    refreshChrome();

    auto* tap = new TapGestureRecognizer([this](TapGestureStatus status,
                                                Sound* sound) {
        if (status.state == GestureState::END && action)
            action();
    });
    tap->setForceRecognision(true);
    addGestureRecognizer(tap);
}

KeyboardToolbarButton::KeyboardToolbarButton(const std::string& title,
                                             short keyCode, char modifiers) {
    action = [keyCode, modifiers]() { pulseKey(keyCode, modifiers, 0); };
    setup(title);
}

KeyboardToolbarButton::KeyboardToolbarButton(const std::string& title,
                                             std::function<void()> customAction,
                                             bool icon)
    : action(std::move(customAction)) {
    setup(title, icon);
}

KeyboardToolbarView::KeyboardToolbarView() : Box(Axis::ROW) {
    setHeight(View::AUTO);
    setAlignItems(AlignItems::CENTER);
    setJustifyContent(JustifyContent::SPACE_BETWEEN);
    setPaddingTop(6);
    setPaddingBottom(10 + (int)(kButtonHeight * 0.2f));
    setPaddingLeft(8);
    setPaddingRight(8);
    setFocusable(false);
    applyOpacityFromSettings();

    // Material: settings / play_arrow / volume_up / volume_down / volume_off
    constexpr const char* kIconSettings = "\uE8B8";
    constexpr const char* kIconPlay = "\uE037";
    constexpr const char* kIconVolUp = "\uE050";
    constexpr const char* kIconVolDown = "\uE04D";
    constexpr const char* kIconMute = "\uE04F";

    // WinA | Play Vol+ Vol- Mute | AltTab Alt WinTab | Copy Cut Paste Undo | All
    addView(new KeyboardToolbarButton(kIconSettings, pulseWinA, true));
    addView(makeDivider());
    addView(new KeyboardToolbarButton(
        kIconPlay, []() { pulseMediaKey(kVkMediaPlayPause); }, true));
    addView(new KeyboardToolbarButton(
        kIconVolUp, []() { pulseMediaKey(kVkVolumeUp); }, true));
    addView(new KeyboardToolbarButton(
        kIconVolDown, []() { pulseMediaKey(kVkVolumeDown); }, true));
    addView(new KeyboardToolbarButton(
        kIconMute, []() { pulseMediaKey(kVkVolumeMute); }, true));
    addView(makeDivider());
    addView(new KeyboardToolbarButton(
        "AltTab", [this]() { performAltTab(); }));
    altButton = new KeyboardToolbarButton("Alt", [this]() { toggleAlt(); });
    addView(altButton);
    addView(new KeyboardToolbarButton("WinTab", pulseWinTab));
    addView(makeDivider());
    addView(new KeyboardToolbarButton("Copy", kVkKeyC, MODIFIER_CTRL));
    addView(new KeyboardToolbarButton("Cut", kVkKeyX, MODIFIER_CTRL));
    addView(new KeyboardToolbarButton("Paste", kVkKeyV, MODIFIER_CTRL));
    addView(new KeyboardToolbarButton("Undo", kVkKeyZ, MODIFIER_CTRL));
    addView(makeDivider());
    addView(new KeyboardToolbarButton("All", kVkKeyA, MODIFIER_CTRL));
}

void KeyboardToolbarView::applyOpacityFromSettings() {
    setAlpha(Settings::instance().multimedia_keyboard_opacity() / 100.0f);
}

void KeyboardToolbarView::applyHeld(bool held) {
    const short menu = normalizedVk(kVkMenu);
    LiSendKeyboardEvent2(menu, held ? KEY_ACTION_DOWN : KEY_ACTION_UP, 0, 0);
    if (altButton)
        altButton->setLatched(held);
}

void KeyboardToolbarView::setAltHeld(bool held) {
    if (!stickyAlt.setHeld(held))
        return;
    applyHeld(held);
}

void KeyboardToolbarView::toggleAlt() {
    auto result = stickyAlt.onEvent(moonlight::MouseModeEvent::ToggleAlt);
    if (result.changed)
        applyHeld(result.held);
}

void KeyboardToolbarView::releaseAlt() { setAltHeld(false); }

void KeyboardToolbarView::performAltTab() {
    // Hold Alt sticky (like OS Alt+Tab), pulse Tab once; user releases Alt
    // after picking a window.
    auto result = stickyAlt.onEvent(moonlight::MouseModeEvent::AltTab);
    if (result.changed)
        applyHeld(result.held);
    if (result.shouldPulseTab)
        pulseTabOnly();
}

void KeyboardToolbarView::performWinTab() { pulseWinTab(); }
