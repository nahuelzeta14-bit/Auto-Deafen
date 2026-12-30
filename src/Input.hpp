#pragma once
#include "Core.hpp"

namespace ad::input {
    bool supported();
    // Queues one press-and-release. Returns immediately; order is preserved.
    void tap(KeyCombo combo);
    // Sends everything still queued on the calling thread (used when the game exits).
    void flush();
}
