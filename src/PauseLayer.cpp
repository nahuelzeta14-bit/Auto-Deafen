#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include "ConfigPopup.hpp"

using namespace geode::prelude;

class $modify(ADPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto sprite = CircleButtonSprite::create(
            createModLogo(Mod::get()), CircleBaseColor::Green, CircleBaseSize::Small);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(ADPauseLayer::onAutoDeafen));
        button->setID("config-button"_spr);

        // Join the right-hand column when node IDs provide it, so that other
        // mods' buttons are laid out around ours.
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(button);
            menu->updateLayout();
        }
        else {
            auto own = CCMenu::create();
            own->setID("config-menu"_spr);
            auto win = CCDirector::sharedDirector()->getWinSize();
            own->setPosition({win.width - 30.f, win.height / 2});
            own->addChild(button);
            this->addChild(own);
        }
    }

    void onAutoDeafen(CCObject*) {
        auto layer = PlayLayer::get();
        if (!layer || !layer->m_level) return;
        if (auto popup = ad::ConfigPopup::create(layer->m_level)) popup->show();
    }
};
