#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/Toggler.hpp>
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
    geode::TextInput* m_input = nullptr;
    cocos2d::CCLabelBMFont* m_keyLabel = nullptr;

    void addToggle(char const* text, cocos2d::CCPoint pos, bool& value);
    void refreshKeyLabel();
    void onBind(cocos2d::CCObject*);
    void onTest(cocos2d::CCObject*);
    void onSave(cocos2d::CCObject*);
};

} // namespace ad
