#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include "Controller.hpp"
#include "Input.hpp"

using namespace geode::prelude;

// One state for the whole game, because Discord's deafen state outlives a level.
static ad::DeafenState s_state;

namespace ad::controller {
    void engage(KeyCombo combo, bool restore) {
        if (s_state.engage(combo, restore)) {
            input::tap(combo);
            log::info("Pressed {} (deafen)", comboName(combo));
        }
    }

    void restore(char const* reason) {
        if (auto combo = s_state.restore()) {
            input::tap(*combo);
            log::info("Pressed {} (restore: {})", comboName(*combo), reason);
        }
    }

    void enteredLevel() { s_state.enteredLevel(); }

    void test(KeyCombo combo) {
        input::tap(combo);
        s_state.toggledManually();
    }
}

$on_game(Exiting) {
    ad::controller::restore("game exit");
    ad::input::flush();
}
