#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "Config.hpp"
#include "Controller.hpp"
#include "Session.hpp"

using namespace geode::prelude;

class $modify(ADPlayLayer, PlayLayer) {
    struct Fields {
        ad::LevelConfig config;
        ad::KeyCombo combo;
        ad::Tracker tracker;
        bool ready = false;
    };

    void reloadSettings() {
        if (!m_level) return;
        m_fields->config = ad::loadConfig(m_level);
        m_fields->combo = ad::loadCombo();
        m_fields->tracker.targetChanged();
        m_fields->ready = true;
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        ad::controller::enteredLevel();
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        this->reloadSettings();
        return true;
    }

    // Progress is checked once per frame, after the game has moved the player.
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto& f = *m_fields.self();
        if (!f.ready || !f.config.enabled || f.combo.empty()) return;
        // Platformer levels have no percentage.
        if (m_isPlatformer || m_hasCompletedLevel) return;
        if (m_isPracticeMode && !f.config.practice) return;
        if (m_startPosObject && !f.config.startPos) return;
        if (!m_player1 || m_player1->m_isDead) return;

        float percent = this->getCurrentPercent();
        if (f.tracker.update(percent, f.config.percent)) {
            ad::controller::engage(f.combo, f.config.restore);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        // Ignored hits (anticheat spike, noclip mods) leave the player alive.
        if (player && player->m_isDead) ad::controller::restore("death");
    }

    void levelComplete() {
        ad::controller::restore("level complete");
        PlayLayer::levelComplete();
    }

    // Covers restart, respawn, checkpoint reload and practice mode changes.
    void resetLevel() {
        ad::controller::restore("new attempt");
        m_fields->tracker.newAttempt();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        ad::controller::restore("quit");
        m_fields->ready = false;
        PlayLayer::onQuit();
    }

    // Safety net for mods that leave the level without calling onQuit.
    void onExit() {
        ad::controller::restore("level closed");
        PlayLayer::onExit();
    }
};

namespace ad::session {
    void reload() {
        if (auto layer = PlayLayer::get()) {
            static_cast<ADPlayLayer*>(layer)->reloadSettings();
            if (!static_cast<ADPlayLayer*>(layer)->m_fields->config.enabled) {
                controller::restore("disabled");
            }
        }
    }
}
