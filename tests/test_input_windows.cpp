// Sends real SendInput events and records them with a low-level keyboard hook.
#include "../src/Input.hpp"
#include <windows.h>
#include <cstdio>
#include <vector>

static std::vector<ad::KeyStroke> seen;

static LRESULT CALLBACK hook(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION) {
        auto k = reinterpret_cast<KBDLLHOOKSTRUCT*>(l);
        seen.push_back({k->vkCode, w == WM_KEYDOWN || w == WM_SYSKEYDOWN});
    }
    return CallNextHookEx(nullptr, code, w, l);
}

int main() {
    auto h = SetWindowsHookExW(WH_KEYBOARD_LL, hook, GetModuleHandleW(nullptr), 0);
    if (!h) { std::puts("cannot install hook"); return 2; }
    ad::input::tap({'D', ad::ModCtrl | ad::ModShift});
    ad::input::tap({0x7C, 0});
    DWORD start = GetTickCount();
    while (GetTickCount() - start < 1500) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&msg);
        Sleep(1);
    }
    UnhookWindowsHookEx(h);
    for (auto s : seen) std::printf("vk=0x%02X %s\n", static_cast<unsigned>(s.vk), s.down ? "down" : "up");
    return seen.size() == 8 ? 0 : 1;
}
