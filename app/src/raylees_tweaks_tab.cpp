//
//  raylees_tweaks_tab.cpp
//  Moonlight
//

#include "raylees_tweaks_tab.hpp"
#include "Settings.hpp"
#include "link_test_view.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace brls;
using namespace brls::literals;

namespace {

float opacityPercentToProgress(int percent) {
    return (percent - 25) / 75.0f;
}

int opacityProgressToPercent(float progress) {
    int percent = (int)std::lround(25.0f + progress * 75.0f);
    if (percent < 25)
        percent = 25;
    else if (percent > 100)
        percent = 100;
    return percent;
}

float bipolarToProgress(int value) { return (value + 100) / 200.0f; }

int progressToBipolar(float progress) {
    return std::clamp((int)std::lround(progress * 200.0f - 100.0f), -100, 100);
}

float percentToProgress(int value) { return value / 200.0f; }

int progressToPercent(float progress) {
    return std::clamp((int)std::lround(progress * 200.0f), 0, 200);
}

std::string formatSigned(int value) {
    if (value > 0)
        return "+" + std::to_string(value);
    return std::to_string(value);
}

} // namespace

void RayleesTweaksTab::refreshMultimediaOpacityVisibility() {
    const auto vis = Settings::instance().multimedia_keyboard()
                         ? Visibility::VISIBLE
                         : Visibility::GONE;
    multimediaOpacityHeader->setVisibility(vis);
    multimediaOpacitySlider->setVisibility(vis);
}

RayleesTweaksTab::RayleesTweaksTab() {
    this->inflateFromXMLRes("xml/tabs/raylees_tweaks.xml");

    frameQueue->setText("settings/frame_buffer"_i18n);
    frameQueue->setData({"1", "2", "3", "4"});
    const int queued = Settings::instance().frames_queue_size();
    frameQueue->setSelection(queued >= 1 && queued <= 4 ? queued - 1 : 0);
    frameQueue->getEvent()->subscribe([](int selected) {
        Settings::instance().set_frames_queue_size(selected + 1);
        Settings::instance().save();
    });

    multimediaKeyboard->init("tweaks/multimedia_keyboard"_i18n,
                             Settings::instance().multimedia_keyboard(),
                             [this](bool value) {
                                 Settings::instance().set_multimedia_keyboard(value);
                                 Settings::instance().save();
                                 refreshMultimediaOpacityVisibility();
                             });

    const int opacity = Settings::instance().multimedia_keyboard_opacity();
    multimediaOpacityHeader->setSubtitle(std::to_string(opacity) + "%");
    multimediaOpacitySlider->getProgressEvent()->subscribe([this](float value) {
        const int percent = opacityProgressToPercent(value);
        Settings::instance().set_multimedia_keyboard_opacity(percent);
        Settings::instance().save();
        multimediaOpacityHeader->setSubtitle(std::to_string(percent) + "%");
    });
    multimediaOpacitySlider->setProgress(opacityPercentToProgress(opacity));
    refreshMultimediaOpacityVisibility();

    stabilityInfo->init("tweaks/stability_info"_i18n,
                        Settings::instance().stability_info(), [](bool value) {
                            Settings::instance().set_stability_info(value);
                            Settings::instance().save();
                        });

    mouseLShortcut->setText("tweaks/mouse_l"_i18n);
    mouseLShortcut->setData(
        {"mouse_input/alt_tab"_i18n, "mouse_input/win_tab"_i18n});
    mouseLShortcut->setSelection(
        Settings::instance().mouse_l_shortcut() == MouseLShortcut::WinTab ? 1
                                                                         : 0);
    mouseLShortcut->getEvent()->subscribe([](int selected) {
        Settings::instance().set_mouse_l_shortcut(
            selected == 1 ? MouseLShortcut::WinTab : MouseLShortcut::AltTab);
        Settings::instance().save();
    });

    bindColorGradeControls();

    const auto hosts = Settings::instance().hosts();
    linkTest->setText("Link test");
    if (hosts.empty()) {
        linkHost->setVisibility(Visibility::GONE);
        linkTest->setDetailText("Add a host first");
        return;
    }

    std::vector<std::string> names;
    names.reserve(hosts.size());
    for (const Host& host : hosts)
        names.push_back(host.hostname.empty() ? host.preferred_address() : host.hostname);
    linkHost->setText("Host");
    linkHost->setData(names);
    linkHost->setSelection(0);
    linkHost->getEvent()->subscribe([this](int selected) { hostIndex = selected; });
    linkTest->setDetailText("Picture and graphs");
    linkTest->registerClickAction([this](View*) {
        const auto currentHosts = Settings::instance().hosts();
        if (currentHosts.empty())
            return true;
        const int index = std::clamp(hostIndex, 0, static_cast<int>(currentHosts.size()) - 1);
        auto* view = new LinkTestView(currentHosts[index]);
        view->getAppletFrameItem()->title = "Link test";
        auto* frame = new AppletFrame(view);
        frame->setHeaderVisibility(Visibility::GONE);
        frame->setFooterVisibility(Visibility::GONE);
        frame->setBackground(ViewBackground::NONE);
        Application::pushActivity(new Activity(frame));
        return true;
    });
}

void RayleesTweaksTab::bindColorGradeControls() {
    const int brightness = Settings::instance().brightness();
    brightnessHeader->setSubtitle(formatSigned(brightness));
    brightnessSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToBipolar(value);
        Settings::instance().set_brightness(next);
        Settings::instance().save();
        brightnessHeader->setSubtitle(formatSigned(next));
    });
    brightnessSlider->setProgress(bipolarToProgress(brightness));

    const int contrast = Settings::instance().contrast();
    contrastHeader->setSubtitle(std::to_string(contrast) + "%");
    contrastSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToPercent(value);
        Settings::instance().set_contrast(next);
        Settings::instance().save();
        contrastHeader->setSubtitle(std::to_string(next) + "%");
    });
    contrastSlider->setProgress(percentToProgress(contrast));

    const int saturation = Settings::instance().saturation();
    saturationHeader->setSubtitle(std::to_string(saturation) + "%");
    saturationSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToPercent(value);
        Settings::instance().set_saturation(next);
        Settings::instance().save();
        saturationHeader->setSubtitle(std::to_string(next) + "%");
    });
    saturationSlider->setProgress(percentToProgress(saturation));

    const int gamma = Settings::instance().gamma();
    gammaHeader->setSubtitle(std::to_string(gamma) + "%");
    gammaSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToPercent(value);
        Settings::instance().set_gamma(next);
        Settings::instance().save();
        gammaHeader->setSubtitle(std::to_string(next) + "%");
    });
    gammaSlider->setProgress(percentToProgress(gamma));

    const int rgbR = Settings::instance().rgb_r();
    rgbRHeader->setSubtitle(formatSigned(rgbR));
    rgbRSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToBipolar(value);
        Settings::instance().set_rgb_r(next);
        Settings::instance().save();
        rgbRHeader->setSubtitle(formatSigned(next));
    });
    rgbRSlider->setProgress(bipolarToProgress(rgbR));

    const int rgbG = Settings::instance().rgb_g();
    rgbGHeader->setSubtitle(formatSigned(rgbG));
    rgbGSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToBipolar(value);
        Settings::instance().set_rgb_g(next);
        Settings::instance().save();
        rgbGHeader->setSubtitle(formatSigned(next));
    });
    rgbGSlider->setProgress(bipolarToProgress(rgbG));

    const int rgbB = Settings::instance().rgb_b();
    rgbBHeader->setSubtitle(formatSigned(rgbB));
    rgbBSlider->getProgressEvent()->subscribe([this](float value) {
        const int next = progressToBipolar(value);
        Settings::instance().set_rgb_b(next);
        Settings::instance().save();
        rgbBHeader->setSubtitle(formatSigned(next));
    });
    rgbBSlider->setProgress(bipolarToProgress(rgbB));
}

RayleesTweaksTab::~RayleesTweaksTab() { Settings::instance().save(); }

brls::View* RayleesTweaksTab::create() { return new RayleesTweaksTab(); }
