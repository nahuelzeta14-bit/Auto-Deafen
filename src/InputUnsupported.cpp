// Non-Windows builds: key simulation is not implemented. The UI says so.
#include "Input.hpp"

namespace ad::input {
    bool supported() { return false; }
    void tap(KeyCombo) {}
    void flush() {}
}
