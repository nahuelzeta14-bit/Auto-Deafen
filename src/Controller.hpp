#pragma once
#include "Core.hpp"

namespace ad::controller {
    void engage(KeyCombo combo, bool restore);
    void restore(char const* reason);
    void enteredLevel();
    void test(KeyCombo combo);
}
