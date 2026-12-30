// Platform-independent logic (no Geode, no Windows) so it can be unit tested.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ad {

// Same bit values as geode::KeyboardModifier.
enum Mod_ : uint8_t { ModShift = 1, ModCtrl = 2, ModAlt = 4, ModWin = 8 };

// Windows virtual-key codes used by the logic below.
enum : uint32_t {
    KShift = 0x10, KCtrl = 0x11, KAlt = 0x12, KEscape = 0x1B, KSpace = 0x20,
    KUp = 0x26, KF4 = 0x73, KLWin = 0x5B, KRWin = 0x5C
};

struct KeyCombo {
    uint32_t vk = 0;
    uint8_t mods = 0;
    bool empty() const { return vk == 0; }
};

struct KeyStroke {
    uint32_t vk;
    bool down;
};

inline bool isModifierKey(uint32_t vk) {
    return (vk >= KShift && vk <= KAlt) || (vk >= 0xA0 && vk <= 0xA5) || vk == KLWin || vk == KRWin;
}

// The synthetic key also reaches the game, so keys that would play the level or
// pause it are refused.
inline char const* rejectReason(KeyCombo c) {
    if (c.vk == 0) return "No key selected.";
    if (c.vk < 0x08) return "Mouse buttons are not supported.";
    if (isModifierKey(c.vk)) return "Add a normal key to the modifier.";
    if (c.vk == KEscape) return "Escape would pause the game.";
    if (c.mods == 0 && (c.vk == KSpace || c.vk == KUp || c.vk == 'W'))
        return "That key makes the player jump.";
    if ((c.mods & ModAlt) && c.vk == KF4) return "Alt+F4 would close the game.";
    return nullptr;
}

// Press order: modifiers, key. Release order: key, modifiers reversed.
// Modifiers the player is already holding are left alone, so they are not released.
inline std::vector<KeyStroke> buildStrokes(KeyCombo c, uint8_t heldMods) {
    static constexpr struct { uint8_t bit; uint32_t vk; } order[] = {
        {ModCtrl, KCtrl}, {ModShift, KShift}, {ModAlt, KAlt}, {ModWin, KLWin}
    };
    std::vector<KeyStroke> out;
    std::vector<uint32_t> pressed;
    for (auto m : order) {
        if ((c.mods & m.bit) && !(heldMods & m.bit)) {
            out.push_back({m.vk, true});
            pressed.push_back(m.vk);
        }
    }
    out.push_back({c.vk, true});
    out.push_back({c.vk, false});
    for (auto it = pressed.rbegin(); it != pressed.rend(); ++it) out.push_back({*it, false});
    return out;
}

inline std::string keyName(uint32_t vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, static_cast<char>(vk));
    if (vk >= 0x70 && vk <= 0x87) return "F" + std::to_string(vk - 0x6F);
    if (vk >= 0x60 && vk <= 0x69) return "Num " + std::to_string(vk - 0x60);
    switch (vk) {
        case 0x08: return "Backspace";
        case 0x09: return "Tab";
        case 0x0D: return "Enter";
        case 0x13: return "Pause";
        case 0x20: return "Space";
        case 0x21: return "Page Up";
        case 0x22: return "Page Down";
        case 0x23: return "End";
        case 0x24: return "Home";
        case 0x25: return "Left";
        case 0x26: return "Up";
        case 0x27: return "Right";
        case 0x28: return "Down";
        case 0x2D: return "Insert";
        case 0x2E: return "Delete";
        case 0x6A: return "Num *";
        case 0x6B: return "Num +";
        case 0x6D: return "Num -";
        case 0x6E: return "Num .";
        case 0x6F: return "Num /";
        case 0x91: return "Scroll Lock";
    }
    char buf[16];
    std::snprintf(buf, sizeof(buf), "Key 0x%02X", static_cast<unsigned>(vk));
    return buf;
}

inline std::string comboName(KeyCombo c) {
    if (c.empty()) return "Not set";
    std::string s;
    if (c.mods & ModCtrl) s += "Ctrl+";
    if (c.mods & ModShift) s += "Shift+";
    if (c.mods & ModAlt) s += "Alt+";
    if (c.mods & ModWin) s += "Win+";
    return s + keyName(c.vk);
}

// Accepts "50", "50%", "62.5" (0-100) and "0.5" / "0,5" (0-1 fraction).
// A value is a fraction only if it has a decimal separator and is <= 1:
// "1" means 1%, "1.0" means 100%.
inline std::optional<float> parsePercent(std::string_view text) {
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
    while (!text.empty() && text.back() == ' ') text.remove_suffix(1);
    if (!text.empty() && text.back() == '%') text.remove_suffix(1);

    double value = 0, scale = 1;
    bool digits = false, decimal = false;
    for (char ch : text) {
        if (ch >= '0' && ch <= '9') {
            digits = true;
            if (decimal) value += (ch - '0') * (scale /= 10);
            else value = value * 10 + (ch - '0');
            if (value > 1000) return std::nullopt;
        }
        else if ((ch == '.' || ch == ',') && !decimal) decimal = true;
        else return std::nullopt;
    }
    if (!digits) return std::nullopt;
    if (decimal && value <= 1.0) value *= 100;
    if (value > 100) return std::nullopt;
    return static_cast<float>(value);
}

inline std::string formatPercent(float p) {
    char buf[16];
    // Keep a value of exactly 1% as "1" so it does not read back as a fraction.
    if (std::fabs(p - std::round(p)) < 0.001f) std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::round(p)));
    else std::snprintf(buf, sizeof(buf), "%.2f", p);
    return buf;
}

// Fires at most once per attempt, and only when progress goes from below the
// target to reaching it. A StartPos or checkpoint past the target never fires.
class Tracker {
    bool m_armed = false;
    bool m_fired = false;
public:
    void newAttempt() { m_armed = false; m_fired = false; }
    void targetChanged() { m_armed = false; }
    bool update(float percent, float target) {
        if (m_fired) return false;
        if (percent < target || (target <= 0.f && percent <= 0.01f)) m_armed = true;
        if (!m_armed || percent < target) return false;
        m_fired = true;
        return true;
    }
};

// Remembers whether we pressed the toggle and still owe the matching press.
class DeafenState {
    bool m_deafened = false;
    bool m_restore = true;
    KeyCombo m_sent;
public:
    bool deafened() const { return m_deafened; }
    // Returns true if the combo must be sent now.
    bool engage(KeyCombo combo, bool restore) {
        if (m_deafened || combo.empty()) return false;
        m_deafened = true;
        m_restore = restore;
        m_sent = combo;
        return true;
    }
    // Returns the combo to send, if any. Uses the combo that was actually sent,
    // even if the keybind has been changed since.
    std::optional<KeyCombo> restore() {
        if (!m_deafened || !m_restore) return std::nullopt;
        m_deafened = false;
        return m_sent;
    }
    // Entering a level: with auto-restore off, the player undeafens by hand.
    void enteredLevel() { if (!m_restore) m_deafened = false; }
    // The player pressed the combo through the Test button.
    void toggledManually() { m_deafened = false; }
};

} // namespace ad
