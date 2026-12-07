//
//  streaming_input_overlay.cpp
//  Moonlight
//
//  Created by Даниил Виноградов on 25.08.2021.
//

#include "streaming_input_overlay.hpp"
#include "InputManager.hpp"
#include "Settings.hpp"
#include <Limelight.h>

using namespace brls;

StreamingInputOverlay::StreamingInputOverlay(StreamingView* streamView)
    : streamView(streamView) {
    this->inflateFromXMLRes("xml/views/stream_input_overlay.xml");

    inner->setHideHighlightBackground(true);
    inner->setHideHighlightBorder(true);

    //    hintBar->setAlpha(0.3f);
    NVGcolor color = Application::getTheme()["brls/background"];
    color.a = 0.3f;
    hintBar->setBackgroundColor(color);

    addGestureRecognizer(
        new TapGestureRecognizer([this](TapGestureStatus status, Sound* sound) {
            if (status.state == GestureState::END)
                this->dismiss();
        }));

    applet->addGestureRecognizer(new TapGestureRecognizer(
        [this](TapGestureStatus status, Sound* sound) {}));

    populateHintWithDefaultItems();

    // Persistent bottom Windows strip for mouse mode (not part of X keyboard).
    keyboardToolbar = new KeyboardToolbarView();
    inner->addView(keyboardToolbar);
    refreshToolbarVisibility();

    inner->registerAction("hints/back"_i18n, ControllerButton::BUTTON_B,
                          [this](View* view) {
                              if (this->isKeyboardOpen) {
                                  this->toggleKeyboard();
                                  return true;
                              }
                              dismiss();
                              return true;
                          });
}

StreamingInputOverlay::~StreamingInputOverlay() {
    if (keyboardToolbar)
        keyboardToolbar->releaseAlt();
    releaseArrowKeys();
}

void StreamingInputOverlay::syncArrowKey(bool pressed, bool& wasPressed,
                                         short keyCode) {
    if (pressed == wasPressed)
        return;
    wasPressed = pressed;
    LiSendKeyboardEvent(keyCode, pressed ? KEY_ACTION_DOWN : KEY_ACTION_UP, 0);
}

void StreamingInputOverlay::releaseArrowKeys() {
    syncArrowKey(false, arrowLeftPressed, 0x25);
    syncArrowKey(false, arrowUpPressed, 0x26);
    syncArrowKey(false, arrowRightPressed, 0x27);
    syncArrowKey(false, arrowDownPressed, 0x28);
}

void StreamingInputOverlay::onFocusGained() {
    View::onFocusGained();
    Application::giveFocus(this);
}

void StreamingInputOverlay::draw(NVGcontext* vg, float x, float y, float width,
                                 float height, Style style, FrameContext* ctx) {
    Box::draw(vg, x, y, width, height, style, ctx);

    // Keyboard
    if (keyboard) {
        static KeyboardState oldKeyboardState;
        KeyboardState keyboardState = keyboard->getKeyboardState();

        for (int i = 0; i < _VK_KEY_MAX; i++) {
            if (keyboardState.keys[i] != oldKeyboardState.keys[i]) {
                oldKeyboardState.keys[i] = keyboardState.keys[i];
                LiSendKeyboardEvent(
                    keyboard->getKeyCode((KeyboardKeys)i),
                    keyboardState.keys[i] ? KEY_ACTION_DOWN : KEY_ACTION_UP, 0);
            }
        }
    }

    if (!isKeyboardOpen) {

        ControllerState controller;
        Application::getPlatform()
            ->getInputManager()
            ->updateUnifiedControllerState(&controller);

        // Add setting with range 10 - 30
        float mouseSpeed = 15;

        if (controller.buttons[BUTTON_RB])
            mouseSpeed += 10;
        if (controller.buttons[BUTTON_LB])
            mouseSpeed -= 10;

        float x = controller.axes[LEFT_X] * mouseSpeed;
        float y = controller.axes[LEFT_Y] * mouseSpeed;

        // Dead zone prevents from mouse drifting
        if (x < 2 && x > -2)
            x = 0;
        if (y < 2 && y > -2)
            y = 0;

        if (x != 0 || y != 0) {
            float multiplier =
                Settings::instance().get_mouse_speed_multiplier() / 100.f *
                    1.5f +
                0.5f;
            LiSendMouseMoveEvent(x * multiplier, y * multiplier);
        }

        static bool old_l_pressed;
        static bool old_r_pressed;

        float scroll_y = controller.axes[brls::RIGHT_Y];
        bool l_pressed = controller.buttons[brls::BUTTON_RT];
        bool r_pressed = controller.buttons[brls::BUTTON_LT];

        // Dead zone prevents from mouse drifting
        if (scroll_y < 0.2f && scroll_y > -0.2f)
            scroll_y = 0;

        // Left mouse button
        if (l_pressed != old_l_pressed) {
            old_l_pressed = l_pressed;
            auto lb = Settings::instance().swap_mouse_keys()
                          ? BUTTON_MOUSE_RIGHT
                          : BUTTON_MOUSE_LEFT;
            // StickyAltPolicy: LeftMousePress releases latched Alt.
            if (l_pressed && lb == BUTTON_MOUSE_LEFT && keyboardToolbar)
                keyboardToolbar->releaseAlt();
            LiSendMouseButtonEvent(
                l_pressed ? BUTTON_ACTION_PRESS : BUTTON_ACTION_RELEASE, lb);
        }

        // Right mouse button
        if (r_pressed != old_r_pressed) {
            old_r_pressed = r_pressed;
            auto rb = Settings::instance().swap_mouse_keys()
                          ? BUTTON_MOUSE_LEFT
                          : BUTTON_MOUSE_RIGHT;
            if (r_pressed && rb == BUTTON_MOUSE_LEFT && keyboardToolbar)
                keyboardToolbar->releaseAlt();
            LiSendMouseButtonEvent(
                r_pressed ? BUTTON_ACTION_PRESS : BUTTON_ACTION_RELEASE, rb);
        }

        // Scroll
        if (Settings::instance().swap_mouse_scroll())
            scroll_y *= -1;

        std::chrono::high_resolution_clock::time_point timeNow =
            std::chrono::high_resolution_clock::now();
        static std::chrono::high_resolution_clock::time_point timeStamp =
            timeNow;

        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                            timeNow - timeStamp)
                            .count();
        if (scroll_y != 0 && duration > 550 - abs(scroll_y) * 500) {
            timeStamp = timeNow;
            brls::Logger::info("Scroll sended: {}", scroll_y);
            MoonlightInputManager::instance().sendMouseScroll({0, scroll_y > 0 ? 1.0f : -1.0f});
        }

        // D-pad sends arrow keys while mouse input mode is active.
        syncArrowKey(controller.buttons[BUTTON_LEFT], arrowLeftPressed, 0x25);
        syncArrowKey(controller.buttons[BUTTON_UP], arrowUpPressed, 0x26);
        syncArrowKey(controller.buttons[BUTTON_RIGHT], arrowRightPressed, 0x27);
        syncArrowKey(controller.buttons[BUTTON_DOWN], arrowDownPressed, 0x28);
    }
}

void StreamingInputOverlay::refreshToolbarVisibility() {
    if (!keyboardToolbar)
        return;
    keyboardToolbar->applyOpacityFromSettings();
    const bool show = !isKeyboardOpen &&
                      Settings::instance().multimedia_keyboard() &&
                      !toolbarHiddenByUser;
    keyboardToolbar->setVisibility(show ? Visibility::VISIBLE
                                        : Visibility::GONE);
}

void StreamingInputOverlay::toggleToolbarVisibility() {
    if (!Settings::instance().multimedia_keyboard())
        return;
    toolbarHiddenByUser = !toolbarHiddenByUser;
    refreshToolbarVisibility();
}

void StreamingInputOverlay::sendLShortcut() {
    // L: Alt+Tab (sticky Alt) or Win+Tab, from Raylee's Tweaks.
    if (Settings::instance().mouse_l_shortcut() == MouseLShortcut::WinTab) {
        if (keyboardToolbar) {
            keyboardToolbar->performWinTab();
            return;
        }
        constexpr short kVkLWin = 0x5B;
        constexpr short kVkTab = 0x09;
        const short win = (short)(kVkLWin | 0x8000);
        const short tab = (short)(kVkTab | 0x8000);
        LiSendKeyboardEvent2(win, KEY_ACTION_DOWN, MODIFIER_EXTENDED, 0);
        LiSendKeyboardEvent2(tab, KEY_ACTION_DOWN, 0, 0);
        brls::delay(100, [win, tab]() {
            LiSendKeyboardEvent2(tab, KEY_ACTION_UP, 0, 0);
            LiSendKeyboardEvent2(win, KEY_ACTION_UP, MODIFIER_EXTENDED, 0);
        });
        return;
    }

    if (keyboardToolbar) {
        keyboardToolbar->performAltTab();
        return;
    }
    constexpr short kVkMenu = 0x12;
    constexpr short kVkTab = 0x09;
    const short menu = (short)(kVkMenu | 0x8000);
    const short tab = (short)(kVkTab | 0x8000);
    LiSendKeyboardEvent2(menu, KEY_ACTION_DOWN, 0, 0);
    LiSendKeyboardEvent2(tab, KEY_ACTION_DOWN, MODIFIER_ALT, 0);
    brls::delay(80, [tab]() {
        LiSendKeyboardEvent2(tab, KEY_ACTION_UP, MODIFIER_ALT, 0);
    });
}

void StreamingInputOverlay::toggleHintsVisibility() {
    hideHints = !hideHints;
    // Same deferral as keyboard toggle — hint hide mutates the focused tree.
    brls::delay(1, [this]() { refreshKeyboard(); });
}

void StreamingInputOverlay::toggleKeyboard() {
    isKeyboardOpen = !isKeyboardOpen;
    if (isKeyboardOpen)
        releaseArrowKeys();

    // StickyAltPolicy::OpenKeyboard/CloseKeyboard require deferring the
    // Borealis focus/action rebuild — doing it inside the X/B gamepad
    // action callback crashes on Switch.
    brls::delay(1, [this]() { refreshKeyboard(); });
}

static void sendClick(char key) {
    LiSendKeyboardEvent(key, KEY_ACTION_DOWN, 0);
    brls::delay(100, [key]() {
        LiSendKeyboardEvent(key, KEY_ACTION_UP, 0);
    });
}

void StreamingInputOverlay::sendEnter() {
    // StickyAltPolicy: Enter releases latched Alt.
    if (keyboardToolbar)
        keyboardToolbar->releaseAlt();
    sendClick(0x0D);
}

void StreamingInputOverlay::refreshKeyboard() {
    if (!isKeyboardOpen && hideHints) {
        if (!hintBar->isHidden())
            hintBar->hide([] {});
    } else if (hintBar->isHidden()) {
        hintBar->show([] {});
    }

    // Move focus off the keyboard before tearing it down — removing a focused
    // view crashes Borealis on Switch.
    Application::giveFocus(this);

    if (!isKeyboardOpen) {
        if (keyboard) {
            inner->removeView(keyboard);
            keyboard = nullptr;
        }
    } else {
        // Sticky Alt from the multimedia strip must not stay down under the
        // full keyboard, and the strip itself stays out of the focus tree.
        if (keyboardToolbar) {
            keyboardToolbar->releaseAlt();
            keyboardToolbar->setVisibility(Visibility::GONE);
        }
        if (!keyboard) {
            keyboard = new KeyboardView(true);
            inner->addView(keyboard);
        }
    }
    refreshToolbarVisibility();

    // Clear old actions
    for (auto action : actionsToFree) {
        unregisterAction(action);
    }
    actionsToFree.clear();

    if (!isKeyboardOpen) {
        Application::giveFocus(this);
        populateHintWithDefaultItems();
    } else {
        populateHintWithKeyboardItems();
        // Focus after layout settles — immediate giveFocus on a brand-new
        // KeyboardView has crashed on Switch.
        brls::delay(1, [this]() {
            if (isKeyboardOpen && keyboard)
                Application::giveFocus(keyboard);
        });
    }
    Application::getGlobalHintsUpdateEvent()->fire();
}

void StreamingInputOverlay::populateHintWithDefaultItems() {
    // Minus still hides the top bar; keep it out of the hint strip.
    actionsToFree.push_back(registerAction(
        "mouse_input/hide"_i18n, ControllerButton::BUTTON_BACK,
        [this](View* view) {
            this->toggleHintsVisibility();
            return true;
        },
        true));

    actionsToFree.push_back(registerAction("mouse_input/keyboard"_i18n,
                                           ControllerButton::BUTTON_X,
                                           [this](View* view) {
                                               this->toggleKeyboard();
                                               return true;
                                           }));

    actionsToFree.push_back(registerAction("mouse_input/enter"_i18n,
                                           ControllerButton::BUTTON_A,
                                           [this](View* view) {
                                               this->sendEnter();
                                               return true;
                                           }));

    const std::string lHint =
        Settings::instance().mouse_l_shortcut() == MouseLShortcut::WinTab
            ? "mouse_input/win_tab"_i18n
            : "mouse_input/alt_tab"_i18n;
    actionsToFree.push_back(registerAction(lHint, ControllerButton::BUTTON_LB,
                                           [this](View* view) {
                                               this->sendLShortcut();
                                               return true;
                                           }));

    if (Settings::instance().multimedia_keyboard()) {
        // Material Icons visibility_off + localized "Panel".
        actionsToFree.push_back(registerAction(
            std::string("\uE8F5 ") + "mouse_input/hide_panel"_i18n,
            ControllerButton::BUTTON_RB,
            [this](View* view) {
                this->toggleToolbarVisibility();
                return true;
            }));
    }
}

void StreamingInputOverlay::populateHintWithKeyboardItems() {
    actionsToFree.push_back(registerAction("←",
                                           ControllerButton::BUTTON_LB,
                                           [](View* view) { 
                                                sendClick(0x25);
                                                return true; 
                                            }, false, true));

    actionsToFree.push_back(registerAction("→",
                                           ControllerButton::BUTTON_RB,
                                           [](View* view) {
                                                sendClick(0x27);
                                                return true; 
                                            }, false, true));

    actionsToFree.push_back(registerAction("mouse_input/space"_i18n,
                                           ControllerButton::BUTTON_Y,
                                           [](View* view) { 
                                                sendClick(0x20);
                                                return true; 
                                            }, false, true));

    actionsToFree.push_back(registerAction("mouse_input/delete"_i18n,
                                           ControllerButton::BUTTON_X,
                                           [](View* view) { 
                                                sendClick(0x08);
                                                return true; 
                                            }, false, true));
}

brls::AppletFrame* StreamingInputOverlay::getAppletFrame() { return applet; }
