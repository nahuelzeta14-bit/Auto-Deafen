#include "Input.hpp"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace {

// Discord can miss a press and release sent in the same instant.
constexpr DWORD HOLD_MS = 40;
constexpr DWORD GAP_MS = 20;

bool isExtended(uint32_t vk) {
    switch (vk) {
        case VK_PRIOR: case VK_NEXT: case VK_END: case VK_HOME:
        case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN:
        case VK_INSERT: case VK_DELETE: case VK_DIVIDE: case VK_NUMLOCK:
        case VK_RCONTROL: case VK_RMENU: case VK_LWIN: case VK_RWIN:
        case VK_APPS: case VK_SNAPSHOT:
            return true;
        default:
            return false;
    }
}

void send(ad::KeyStroke stroke) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = static_cast<WORD>(stroke.vk);
    in.ki.wScan = static_cast<WORD>(MapVirtualKeyW(stroke.vk, MAPVK_VK_TO_VSC));
    in.ki.dwFlags = (stroke.down ? 0 : KEYEVENTF_KEYUP) | (isExtended(stroke.vk) ? KEYEVENTF_EXTENDEDKEY : 0);
    SendInput(1, &in, sizeof(INPUT));
}

uint8_t heldModifiers() {
    auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    uint8_t mods = 0;
    if (down(VK_SHIFT)) mods |= ad::ModShift;
    if (down(VK_CONTROL)) mods |= ad::ModCtrl;
    if (down(VK_MENU)) mods |= ad::ModAlt;
    if (down(VK_LWIN) || down(VK_RWIN)) mods |= ad::ModWin;
    return mods;
}

void performTap(ad::KeyCombo combo) {
    auto strokes = ad::buildStrokes(combo, heldModifiers());
    bool releasing = false;
    for (auto stroke : strokes) {
        if (!stroke.down && !releasing) {
            releasing = true;
            Sleep(HOLD_MS);
        }
        send(stroke);
    }
    Sleep(GAP_MS);
}

struct Sender {
    std::mutex queueMutex;
    std::mutex sendMutex;
    std::condition_variable wake;
    std::deque<ad::KeyCombo> queue;

    Sender() {
        std::thread([this] {
            for (;;) {
                {
                    std::unique_lock lock(queueMutex);
                    wake.wait(lock, [this] { return !queue.empty(); });
                }
                drain();
            }
        }).detach();
    }

    void drain() {
        std::lock_guard sending(sendMutex);
        for (;;) {
            ad::KeyCombo next;
            {
                std::lock_guard lock(queueMutex);
                if (queue.empty()) return;
                next = queue.front();
                queue.pop_front();
            }
            performTap(next);
        }
    }
};

// Intentionally never destroyed: joining a thread during DLL unload can deadlock.
Sender& sender() {
    static auto* instance = new Sender();
    return *instance;
}

} // namespace

namespace ad::input {
    bool supported() { return true; }

    void tap(KeyCombo combo) {
        if (combo.empty()) return;
        auto& s = sender();
        {
            std::lock_guard lock(s.queueMutex);
            s.queue.push_back(combo);
        }
        s.wake.notify_one();
    }

    void flush() { sender().drain(); }
}
