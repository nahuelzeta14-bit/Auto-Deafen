#pragma once
#include <Geode/Geode.hpp>
#include "Core.hpp"

namespace ad {

struct LevelConfig {
    bool enabled = true;
    float percent = 50.f;
    bool restore = true;
    bool practice = false;
    bool startPos = false;
};

// Online levels are keyed by ID; local/editor levels (ID 0) by name.
inline std::string levelKey(GJGameLevel* level) {
    int id = level->m_levelID.value();
    if (id > 0) return fmt::format("level-{}", id);
    return fmt::format("local-{}", std::string(level->m_levelName));
}

inline bool hasLevelConfig(GJGameLevel* level) {
    return geode::Mod::get()->getSaveContainer().contains(levelKey(level));
}

inline LevelConfig loadConfig(GJGameLevel* level) {
    auto key = hasLevelConfig(level) ? levelKey(level) : std::string("defaults");
    auto json = geode::Mod::get()->getSavedValue<matjson::Value>(key);
    LevelConfig c;
    c.enabled = json["enabled"].asBool().unwrapOr(c.enabled);
    c.percent = static_cast<float>(json["percent"].asDouble().unwrapOr(c.percent));
    c.restore = json["restore"].asBool().unwrapOr(c.restore);
    c.practice = json["practice"].asBool().unwrapOr(c.practice);
    c.startPos = json["startpos"].asBool().unwrapOr(c.startPos);
    return c;
}

// perLevel = true stores an override for this level; false updates the shared
// defaults and removes this level's override.
inline void saveConfig(GJGameLevel* level, LevelConfig const& c, bool perLevel) {
    auto json = matjson::makeObject({
        {"enabled", c.enabled},
        {"percent", static_cast<double>(c.percent)},
        {"restore", c.restore},
        {"practice", c.practice},
        {"startpos", c.startPos},
    });
    auto mod = geode::Mod::get();
    if (perLevel) {
        mod->setSavedValue<matjson::Value>(levelKey(level), json);
    }
    else {
        mod->getSaveContainer().erase(levelKey(level));
        mod->setSavedValue<matjson::Value>("defaults", json);
    }
}

// The keybind is shared by all levels, like the Discord hotkey it mirrors.
inline KeyCombo loadCombo() {
    auto mod = geode::Mod::get();
    return {
        static_cast<uint32_t>(mod->getSavedValue<int>("key-vk", 0)),
        static_cast<uint8_t>(mod->getSavedValue<int>("key-mods", 0))
    };
}

inline void saveCombo(KeyCombo c) {
    auto mod = geode::Mod::get();
    mod->setSavedValue<int>("key-vk", static_cast<int>(c.vk));
    mod->setSavedValue<int>("key-mods", c.mods);
}

} // namespace ad
