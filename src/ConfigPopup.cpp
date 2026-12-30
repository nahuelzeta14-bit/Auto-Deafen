#include "ConfigPopup.hpp"
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/InfoAlertButton.hpp>
#include <Geode/binding/SliderThumb.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/utils/Keyboard.hpp>
#include "Controller.hpp"
#include "Input.hpp"
#include "Session.hpp"

using namespace geode::prelude;

namespace ad {

static CCLabelBMFont* makeLabel(char const* text, char const* font, float scale, CCPoint pos, CCNode* parent) {
    auto label = CCLabelBMFont::create(text, font);
    label->setScale(scale);
    label->setPosition(pos);
    parent->addChild(label);
    return label;
}

ConfigPopup* ConfigPopup::create(GJGameLevel* level) {
    auto ret = new ConfigPopup();
    if (ret->init(level)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool ConfigPopup::init(GJGameLevel* level) {
    if (!Popup::init(420.f, 290.f)) return false;
    m_level = level;
    m_config = loadConfig(level);
    m_combo = loadCombo();
    m_perLevel = hasLevelConfig(level);
    this->setTitle("Auto Deafen");

    m_summary = makeLabel("", "chatFont.fnt", 0.7f, {210.f, 249.f}, m_mainLayer);

    // Percentage: text box, presets and slider stay in sync.
    this->addPanel({210.f, 204.f}, {390.f, 68.f});
    makeLabel("Percent", "goldFont.fnt", 0.55f, {62.f, 220.f}, m_mainLayer);
    m_input = TextInput::create(70.f, "0-100");
    m_input->setFilter("0123456789.,%");
    m_input->setString(formatPercent(m_config.percent));
    m_input->setPosition({140.f, 220.f});
    m_input->setCallback([this](std::string const& text) {
        if (auto value = parsePercent(text)) {
            m_config.percent = *value;
            m_slider->setValue(*value / 100.f);
            this->refreshSummary();
        }
    });
    m_mainLayer->addChild(m_input);

    float x = 222.f;
    for (int preset : {25, 50, 75, 90}) {
        auto sprite = ButtonSprite::create(
            fmt::format("{}%", preset).c_str(), 30, true, "bigFont.fnt", "GJ_button_05.png", 26.f, 0.5f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(ConfigPopup::onPreset));
        button->setTag(preset);
        button->setPosition({x, 220.f});
        m_buttonMenu->addChild(button);
        x += 48.f;
    }

    m_slider = Slider::create(this, menu_selector(ConfigPopup::onSlider), 0.8f);
    m_slider->setValue(m_config.percent / 100.f);
    m_slider->setPosition({210.f, 188.f});
    m_mainLayer->addChild(m_slider);

    // Keybind
    this->addPanel({210.f, 147.f}, {390.f, 38.f});
    makeLabel("Keybind", "goldFont.fnt", 0.55f, {62.f, 148.f}, m_mainLayer);
    auto keySprite = ButtonSprite::create("", 210, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f);
    auto keyButton = CCMenuItemSpriteExtra::create(keySprite, this, menu_selector(ConfigPopup::onBind));
    keyButton->setPosition({238.f, 147.f});
    m_buttonMenu->addChild(keyButton);
    m_keyLabel = makeLabel("", "bigFont.fnt", 0.5f, {238.f, 148.f}, m_mainLayer);
    m_keyLabel->setZOrder(10);
    this->addInfo("Keybind",
        "Click the box, then press the same keys you use in <cy>Discord</c>. "
        "<cg>Ctrl</c>, <cg>Shift</c> or <cg>Alt</c> work on their own: press and release. "
        "<cr>Esc</c> cancels.", {385.f, 147.f});

    // Options
    this->addPanel({210.f, 87.f}, {390.f, 72.f});
    this->addToggle("Enabled", "Turns Auto Deafen on or off.", {32.f, 108.f}, m_config.enabled);
    this->addToggle("Auto restore",
        "Presses the key again on death, completion, restart or quit.", {222.f, 108.f}, m_config.restore);
    this->addToggle("This level only",
        "Saves these options just for this level. Off: they become the default.", {32.f, 85.f}, m_perLevel);
    this->addToggle("Practice mode", "Also triggers in practice mode.", {222.f, 85.f}, m_config.practice);
    this->addToggle("StartPos",
        "Also triggers when a StartPos is active. Starting past the percent never triggers.",
        {32.f, 62.f}, m_config.startPos);

    auto test = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Test", "goldFont.fnt", "GJ_button_02.png", 0.8f),
        this, menu_selector(ConfigPopup::onTest));
    test->setPosition({150.f, 27.f});
    m_buttonMenu->addChild(test);
    auto save = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Save", "goldFont.fnt", "GJ_button_01.png", 0.8f),
        this, menu_selector(ConfigPopup::onSave));
    save->setPosition({270.f, 27.f});
    m_buttonMenu->addChild(save);

    this->refreshKeyLabel();
    this->refreshSummary();

    // Capture the keybind. The listener is removed together with the popup.
    this->addEventListener(KeyboardInputEvent(), [this](KeyboardInputData& data) {
        if (!m_listening) return ListenerResult::Propagate;
        auto vk = static_cast<uint32_t>(data.native.code);
        // Controller buttons have no native code.
        if (vk == 0) return ListenerResult::Stop;

        std::optional<KeyCombo> combo;
        if (data.action == KeyboardInputData::Action::Press) {
            if (vk == KEscape) {
                this->stopListening();
                return ListenerResult::Stop;
            }
            combo = m_capture.press(vk, data.modifiers.value);
        }
        else if (data.action == KeyboardInputData::Action::Release) {
            combo = m_capture.release(vk);
        }

        if (combo) {
            if (auto reason = rejectReason(*combo)) {
                FLAlertLayer::create("Auto Deafen", reason, "OK")->show();
            }
            else m_combo = *combo;
            this->stopListening();
        }
        return ListenerResult::Stop;
    });

    return true;
}

void ConfigPopup::addPanel(CCPoint center, CCSize size) {
    auto panel = NineSlice::create("square02b_001.png");
    panel->setContentSize(size);
    panel->setColor({0, 0, 0});
    panel->setOpacity(70);
    panel->setPosition(center);
    m_mainLayer->addChild(panel, -1);
}

void ConfigPopup::addInfo(char const* title, char const* help, CCPoint pos) {
    auto info = InfoAlertButton::create(title, help, 0.5f);
    info->setPosition(pos);
    m_buttonMenu->addChild(info);
}

void ConfigPopup::addToggle(char const* text, char const* help, CCPoint pos, bool& value) {
    auto toggle = Toggler::createWithStandardSprites(0.55f, [this, &value](Toggler*, bool on) {
        value = on;
        this->refreshSummary();
    });
    toggle->setToggled(value);
    toggle->setPosition(pos);
    m_mainLayer->addChild(toggle);
    auto label = makeLabel(text, "bigFont.fnt", 0.35f, {pos.x + 16.f, pos.y}, m_mainLayer);
    label->setAnchorPoint({0.f, 0.5f});
    this->addInfo(text, help, {pos.x + 160.f, pos.y});
}

void ConfigPopup::setPercent(float percent) {
    m_config.percent = percent;
    m_input->setString(formatPercent(percent));
    m_slider->setValue(percent / 100.f);
    this->refreshSummary();
}

void ConfigPopup::onSlider(CCObject*) {
    float value = std::round(m_slider->getThumb()->getValue() * 100.f);
    m_config.percent = value;
    m_input->setString(formatPercent(value));
    this->refreshSummary();
}

void ConfigPopup::onPreset(CCObject* sender) {
    m_input->unfocus();
    this->setPercent(static_cast<float>(static_cast<CCNode*>(sender)->getTag()));
}

void ConfigPopup::refreshSummary() {
    std::string text;
    ccColor3B color{255, 255, 255};
    if (!input::supported()) text = "Key simulation is Windows only";
    else if (!m_config.enabled) { text = "Auto Deafen is off"; color = {255, 120, 120}; }
    else if (m_combo.empty()) { text = "Choose a keybind to get started"; color = {255, 210, 90}; }
    else {
        text = fmt::format("Presses {} at {}%", comboName(m_combo), formatPercent(m_config.percent));
        color = {120, 255, 140};
    }
    m_summary->setString(text.c_str());
    m_summary->setColor(color);
    m_summary->limitLabelWidth(380.f, 0.7f, 0.3f);
}

void ConfigPopup::refreshKeyLabel() {
    auto text = m_listening ? std::string("Press keys...") : comboName(m_combo);
    m_keyLabel->setString(text.c_str());
    m_keyLabel->setColor(m_listening ? ccColor3B{255, 230, 80} : ccColor3B{255, 255, 255});
    m_keyLabel->limitLabelWidth(195.f, 0.5f, 0.2f);
}

void ConfigPopup::stopListening() {
    m_listening = false;
    this->refreshKeyLabel();
    this->refreshSummary();
}

void ConfigPopup::onBind(CCObject*) {
    m_input->unfocus();
    m_listening = !m_listening;
    m_capture.reset();
    this->refreshKeyLabel();
}

void ConfigPopup::onTest(CCObject*) {
    m_listening = false;
    m_input->unfocus();
    this->refreshKeyLabel();
    if (!input::supported()) {
        FLAlertLayer::create("Auto Deafen", "Key simulation only works on Windows.", "OK")->show();
    }
    else if (auto reason = rejectReason(m_combo)) {
        FLAlertLayer::create("Auto Deafen", reason, "OK")->show();
    }
    else {
        controller::test(m_combo);
        Notification::create(fmt::format("Sent {}", comboName(m_combo)), NotificationIcon::Info)->show();
    }
}

void ConfigPopup::onSave(CCObject*) {
    auto percent = parsePercent(m_input->getString());
    if (!percent) {
        FLAlertLayer::create("Auto Deafen", "Enter a percentage from 0 to 100.", "OK")->show();
        return;
    }
    if (m_config.enabled) {
        if (auto reason = rejectReason(m_combo)) {
            FLAlertLayer::create("Auto Deafen", reason, "OK")->show();
            return;
        }
    }
    m_config.percent = *percent;
    saveConfig(m_level, m_config, m_perLevel);
    saveCombo(m_combo);
    // Apply to the running level right away.
    session::reload();
    Notification::create("Auto Deafen saved", NotificationIcon::Success)->show();
    this->onClose(nullptr);
}

} // namespace ad
