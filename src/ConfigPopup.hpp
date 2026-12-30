#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Toggler.hpp>
#include <Geode/binding/Slider.hpp>
#include "Config.hpp"

namespace ad {

class ConfigPopup : public geode::Popup {
public:
    static ConfigPopup* create(GJGameLevel* level);

protected:
    bool init(GJGameLevel* level);

private:
    geode::Ref<GJGameLevel> m_level;
    LevelConfig m_config;
    KeyCombo m_combo;
    bool m_perLevel = false;
    bool m_listening = false;
    Capture m_capture;
    Slider* m_slider = nullptr;
    cocos2d::CCLabelBMFont* m_summary = nullptr;
    geode::TextInput* m_input = nullptr;
    cocos2d::CCLabelBMFont* m_keyLabel = nullptr;

    void addPanel(cocos2d::CCPoint center, cocos2d::CCSize size);
    void addToggle(char const* text, char const* help, cocos2d::CCPoint pos, bool& value);
    void addInfo(char const* title, char const* help, cocos2d::CCPoint pos);
    void setPercent(float percent);
    void stopListening();
    void refreshSummary();
    void onSlider(cocos2d::CCObject*);
    void onPreset(cocos2d::CCObject*);
    void refreshKeyLabel();
    void onBind(cocos2d::CCObject*);
    void onTest(cocos2d::CCObject*);
    void onSave(cocos2d::CCObject*);
};

} // namespace ad
