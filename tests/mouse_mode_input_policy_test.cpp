//
// Host unit tests for mouse-mode sticky Alt / hint policy.
// Build+run: scripts/run_host_tests.ps1
//

#include "mouse_mode_input_policy.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

using moonlight::MouseModeEvent;
using moonlight::StickyAltPolicy;

static int g_failed = 0;
static int g_passed = 0;

#define EXPECT_TRUE(expr)                                                      \
    do {                                                                       \
        if (expr) {                                                            \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);        \
        }                                                                      \
    } while (0)

#define EXPECT_EQ(a, b)                                                        \
    do {                                                                       \
        const auto _va = (a);                                                  \
        const auto _vb = (b);                                                  \
        if (_va == _vb) {                                                      \
            ++g_passed;                                                        \
        } else {                                                               \
            ++g_failed;                                                        \
            std::printf("FAIL %s:%d: %s == %s (%d vs %d)\n", __FILE__,         \
                        __LINE__, #a, #b, (int)_va, (int)_vb);                 \
        }                                                                      \
    } while (0)

static void test_alt_tab_latches_without_releasing() {
    StickyAltPolicy policy;
    auto first = policy.onEvent(MouseModeEvent::AltTab);
    EXPECT_TRUE(first.changed);
    EXPECT_TRUE(first.held);
    EXPECT_TRUE(first.shouldPulseTab);
    EXPECT_TRUE(policy.isHeld());

    auto second = policy.onEvent(MouseModeEvent::AltTab);
    EXPECT_TRUE(!second.changed);
    EXPECT_TRUE(second.held);
    EXPECT_TRUE(second.shouldPulseTab);
    EXPECT_TRUE(policy.isHeld());
}

static void test_toggle_alt_latches_and_releases() {
    StickyAltPolicy policy;
    auto on = policy.onEvent(MouseModeEvent::ToggleAlt);
    EXPECT_TRUE(on.changed);
    EXPECT_TRUE(on.held);
    EXPECT_TRUE(!on.shouldPulseTab);

    auto off = policy.onEvent(MouseModeEvent::ToggleAlt);
    EXPECT_TRUE(off.changed);
    EXPECT_TRUE(!off.held);
}

static void test_left_mouse_releases_sticky_alt() {
    StickyAltPolicy policy;
    policy.onEvent(MouseModeEvent::AltTab);
    EXPECT_TRUE(policy.isHeld());

    auto release = policy.onEvent(MouseModeEvent::LeftMousePress);
    EXPECT_TRUE(release.changed);
    EXPECT_TRUE(!release.held);
    EXPECT_TRUE(!policy.isHeld());

    auto again = policy.onEvent(MouseModeEvent::LeftMousePress);
    EXPECT_TRUE(!again.changed);
    EXPECT_TRUE(!again.held);
}

static void test_enter_releases_sticky_alt() {
    StickyAltPolicy policy;
    policy.onEvent(MouseModeEvent::ToggleAlt);
    EXPECT_TRUE(policy.isHeld());

    auto release = policy.onEvent(MouseModeEvent::Enter);
    EXPECT_TRUE(release.changed);
    EXPECT_TRUE(!release.held);
    EXPECT_TRUE(!policy.isHeld());
}

static void test_open_keyboard_releases_alt_and_defers_ui() {
    StickyAltPolicy policy;
    policy.onEvent(MouseModeEvent::AltTab);
    EXPECT_TRUE(policy.isHeld());

    auto open = policy.onEvent(MouseModeEvent::OpenKeyboard);
    EXPECT_TRUE(open.changed);
    EXPECT_TRUE(!open.held);
    EXPECT_TRUE(open.shouldDeferUiRebuild);
    EXPECT_TRUE(!policy.isHeld());
}

static void test_close_keyboard_defers_ui_without_touching_alt() {
    StickyAltPolicy policy;
    policy.onEvent(MouseModeEvent::ToggleAlt);
    EXPECT_TRUE(policy.isHeld());

    auto close = policy.onEvent(MouseModeEvent::CloseKeyboard);
    EXPECT_TRUE(!close.changed);
    EXPECT_TRUE(close.held);
    EXPECT_TRUE(close.shouldDeferUiRebuild);
    EXPECT_TRUE(policy.isHeld());
}

static void test_force_release() {
    StickyAltPolicy policy;
    policy.onEvent(MouseModeEvent::AltTab);
    policy.forceRelease();
    EXPECT_TRUE(!policy.isHeld());
}

static void test_set_held_direct() {
    StickyAltPolicy policy;
    EXPECT_TRUE(policy.setHeld(true));
    EXPECT_TRUE(policy.isHeld());
    EXPECT_TRUE(!policy.setHeld(true));
    EXPECT_TRUE(policy.setHeld(false));
    EXPECT_TRUE(!policy.isHeld());
}

static void test_hint_strip_rules() {
    EXPECT_TRUE(!moonlight::mouseModeShowsStickHints());
    EXPECT_TRUE(!moonlight::mouseModeShowsHideHintsAction());
    EXPECT_TRUE(moonlight::mouseModeHideHintsActionIsHidden());
}

int main() {
    test_alt_tab_latches_without_releasing();
    test_toggle_alt_latches_and_releases();
    test_left_mouse_releases_sticky_alt();
    test_enter_releases_sticky_alt();
    test_open_keyboard_releases_alt_and_defers_ui();
    test_close_keyboard_defers_ui_without_touching_alt();
    test_force_release();
    test_set_held_direct();
    test_hint_strip_rules();

    std::printf("%d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
