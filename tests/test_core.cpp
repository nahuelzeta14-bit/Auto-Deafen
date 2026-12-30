#include "../src/Core.hpp"
#include <cstdlib>
#include <iostream>
using namespace ad;

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; std::exit(1); } ++checks; } while (0)

int main() {
    int checks = 0;
    CHECK(parsePercent("50") == 50.f);
    CHECK(parsePercent("50%") == 50.f);
    CHECK(parsePercent("0.5") == 50.f);
    CHECK(parsePercent("0,5") == 50.f);
    CHECK(parsePercent("62.5") == 62.5f);
    CHECK(parsePercent("1") == 1.f);
    CHECK(parsePercent("1.0") == 100.f);
    CHECK(parsePercent("0") == 0.f);
    CHECK(parsePercent("100") == 100.f);
    CHECK(!parsePercent("101"));
    CHECK(!parsePercent(""));
    CHECK(!parsePercent("."));
    CHECK(!parsePercent("5.5.5"));
    CHECK(!parsePercent("999999999999"));
    CHECK(parsePercent(formatPercent(1.f)) == 1.f);
    CHECK(parsePercent(formatPercent(62.5f)) == 62.5f);

    Tracker t;
    CHECK(!t.update(0, 50));
    CHECK(!t.update(49.9f, 50));
    CHECK(t.update(50.1f, 50));
    CHECK(!t.update(60, 50));            // once per attempt
    CHECK(!t.update(10, 50));
    t.newAttempt();
    CHECK(!t.update(70, 50));            // StartPos past the target
    CHECK(!t.update(90, 50));
    t.newAttempt();
    CHECK(!t.update(70, 50));            // stale value right after a reset
    CHECK(!t.update(0, 50));
    CHECK(t.update(55, 50));
    t.newAttempt();
    CHECK(t.update(0, 0));
    t.newAttempt();
    CHECK(!t.update(40, 0));

    DeafenState s;
    KeyCombo a{'D', ModCtrl}, b{'K', 0};
    CHECK(!s.restore());
    CHECK(s.engage(a, true));
    CHECK(!s.engage(a, true));
    auto r = s.restore();
    CHECK(r && r->vk == a.vk && r->mods == a.mods);
    CHECK(!s.restore());                 // death then reset presses once
    CHECK(s.engage(b, false));
    CHECK(!s.restore());                 // restore disabled
    CHECK(!s.engage(b, false));          // would otherwise undeafen
    s.enteredLevel();
    CHECK(s.engage(b, false));
    s.toggledManually();
    CHECK(!s.deafened());
    CHECK(!s.engage({}, true));

    auto k = buildStrokes({'D', ModCtrl | ModShift}, 0);
    CHECK(k.size() == 6);
    CHECK(k[0].vk == KCtrl && k[0].down);
    CHECK(k[2].vk == 'D' && k[2].down);
    CHECK(k[3].vk == 'D' && !k[3].down);
    CHECK(k[5].vk == KCtrl && !k[5].down);
    CHECK(buildStrokes({'D', ModCtrl}, ModCtrl).size() == 2);  // held Ctrl untouched

    CHECK(rejectReason({}));
    CHECK(rejectReason({KSpace, 0}));
    CHECK(rejectReason({KEscape, 0}));
    CHECK(rejectReason({KF4, ModAlt}));
    CHECK(!rejectReason({0xA2, 0}));     // Ctrl alone
    CHECK(!rejectReason({0xA0, 0}));     // Shift alone
    CHECK(rejectReason({KLWin, 0}));
    CHECK(comboName({0xA2, 0}) == "Left Ctrl");
    CHECK(buildStrokes({0xA0, 0}, 0).size() == 2);
    Capture cap;
    CHECK(!cap.press(0xA2, ModCtrl));
    auto lone = cap.release(0xA2);
    CHECK(lone && lone->vk == 0xA2 && lone->mods == 0);
    cap.reset();
    CHECK(!cap.release(0xA0));           // released, but pressed before listening
    CHECK(!cap.press(0xA2, ModCtrl));
    auto full = cap.press('D', ModCtrl);
    CHECK(full && full->vk == 'D' && full->mods == ModCtrl);
    cap.reset();
    cap.press(0xA2, ModCtrl);
    cap.press(0xA0, ModCtrl | ModShift);
    auto two = cap.release(0xA2);
    CHECK(two && two->vk == 0xA0 && two->mods == ModCtrl);
    CHECK(!rejectReason({'D', ModCtrl | ModShift}));
    CHECK(!rejectReason({0x7C, 0}));     // F13
    CHECK(comboName({'D', ModCtrl | ModShift}) == "Ctrl+Shift+D");
    CHECK(comboName({0x7C, 0}) == "F13");
    std::cout << checks << " checks passed\n";
}
