//
//  streaming_input_overlay.hpp
//  Moonlight
//
//  Created by Даниил Виноградов on 25.08.2021.
//

#pragma once

#include "keyboard_toolbar_view.hpp"
#include "keyboard_view.hpp"
#include "streaming_view.hpp"
#include <borealis.hpp>

class StreamingInputOverlay : public brls::Box {
  public:
    StreamingInputOverlay(StreamingView* streamView);
    ~StreamingInputOverlay() override;

    void show();

    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;
    brls::AppletFrame* getAppletFrame() override;
    void onFocusGained() override;
    bool isTranslucent() override { return true; }

  private:
    StreamingView* streamView;
    KeyboardToolbarView* keyboardToolbar = nullptr;
    KeyboardView* keyboard = nullptr;
    bool isKeyboardOpen = false;
    bool hideHints = false;
    bool toolbarHiddenByUser = false;

    void toggleKeyboard();
    void refreshKeyboard();
    void refreshToolbarVisibility();
    void toggleToolbarVisibility();
    void toggleHintsVisibility();
    void releaseArrowKeys();
    void syncArrowKey(bool pressed, bool& wasPressed, short keyCode);
    void sendLShortcut();
    void sendEnter();

    void populateHintWithDefaultItems();
    void populateHintWithKeyboardItems();

    BRLS_BIND(brls::Box, inner, "inner");
    BRLS_BIND(brls::Box, hintBar, "hint_bar");
    BRLS_BIND(brls::AppletFrame, applet, "applet");

    std::vector<brls::ActionIdentifier> actionsToFree;

    bool arrowLeftPressed = false;
    bool arrowRightPressed = false;
    bool arrowUpPressed = false;
    bool arrowDownPressed = false;
};
