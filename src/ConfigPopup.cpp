#include "ConfigPopup.hpp"
#include <Geode/binding/ButtonSprite.hpp>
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
    if (!Popup::init(340.f, 260.f)) return false;
    m_level = level;
    m_config = loadConfig(level);
    m_combo = loadCombo();
    m_perLevel = hasLevelConfig(level);
    this->setTitle("Auto Deafen");

    this->addToggle("Enabled", {40.f, 212.f}, m_config.enabled);

    makeLabel("Percent", "goldFont.fnt", 0.6f, {70.f, 178.f}, m_mainLayer);
    m_input = TextInput::create(110.f, "0-100");
    m_input->setFilter("0123456789.,%");
    m_input->setString(formatPercent(m_config.percent));
    m_input->setPosition({215.f, 178.f});
    m_mainLayer->addChild(m_input);

    makeLabel("Keybind", "goldFont.fnt", 0.6f, {70.f, 140.f}, m_mainLayer);
    auto keySprite = ButtonSprite::create("", 140, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f);
    auto keyButton = CCMenuItemSpriteExtra::create(keySprite, this, menu_selector(ConfigPopup::onBind));
    auto keyMenu = CCMenu::create();
    keyMenu->setPosition({215.f, 140.f});
    keyMenu->addChild(keyButton);
    m_mainLayer->addChild(keyMenu);
    m_keyLabel = makeLabel("", "bigFont.fnt", 0.5f, {215.f, 141.f}, m_mainLayer);
    m_keyLabel->setZOrder(10);
    this->refreshKeyLabel();

    this->addToggle("Auto restore", {40.f, 102.f}, m_config.restore);
    this->addToggle("This level only", {180.f, 102.f}, m_perLevel);
    this->addToggle("In practice", {40.f, 72.f}, m_config.practice);
    this->addToggle("From StartPos", {180.f, 72.f}, m_config.startPos);

    auto buttons = CCMenu::create();
    buttons->setPosition({170.f, 30.f});
    auto test = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Test"), this, menu_selector(ConfigPopup::onTest));
    test->setPosition({-60.f, 0.f});
    buttons->addChild(test);
    auto save = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Save"), this, menu_selector(ConfigPopup::onSave));
    save->setPosition({60.f, 0.f});
    buttons->addChild(save);
    m_mainLayer->addChild(buttons);

    if (!input::supported()) {
        makeLabel("Key simulation is Windows only", "chatFont.fnt", 0.6f, {170.f, 212.f}, m_mainLayer);
    }

    // Capture the keybind. The listener is removed together with the popup.
    this->addEventListener(KeyboardInputEvent(), [this](KeyboardInputData& data) {
        if (!m_listening) return ListenerResult::Propagate;
        if (data.action != KeyboardInputData::Action::Press) return ListenerResult::Stop;
        auto vk = static_cast<uint32_t>(data.native.code);
        // Controller buttons have no native code.
        if (vk == 0 || isModifierKey(vk)) return ListenerResult::Stop;
        if (vk != KEscape) {
            KeyCombo combo{vk, data.modifiers.value};
            if (auto reason = rejectReason(combo)) {
                FLAlertLayer::create("Auto Deafen", reason, "OK")->show();
            }
            else m_combo = combo;
        }
        m_listening = false;
        this->refreshKeyLabel();
        return ListenerResult::Stop;
    });

    return true;
}

void ConfigPopup::addToggle(char const* text, CCPoint pos, bool& value) {
    auto toggle = Toggler::createWithStandardSprites(0.6f, [&value](Toggler*, bool on) {
        value = on;
    });
    toggle->setToggled(value);
    toggle->setPosition(pos);
    m_mainLayer->addChild(toggle);
    auto label = makeLabel(text, "bigFont.fnt", 0.35f, {pos.x + 18.f, pos.y}, m_mainLayer);
    label->setAnchorPoint({0.f, 0.5f});
}

void ConfigPopup::refreshKeyLabel() {
    auto text = m_listening ? std::string("Press a key...") : comboName(m_combo);
    m_keyLabel->setString(text.c_str());
    m_keyLabel->limitLabelWidth(128.f, 0.5f, 0.2f);
}

void ConfigPopup::onBind(CCObject*) {
    m_input->unfocus();
    m_listening = !m_listening;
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
