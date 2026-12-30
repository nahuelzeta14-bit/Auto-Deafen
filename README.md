# Auto Deafen (GD 2.2091, Geode 6.2.0, Windows)

## Build on Windows
Requirements: Visual Studio 2022 Build Tools ("Desktop development with C++"), CMake 3.29+, Git, Geode CLI.

    geode config setup        # point it at your Geometry Dash folder
    geode sdk install         # once; skip if you already have the SDK
    geode sdk update 6.2.0
    geode sdk install-binaries
    cd auto-deafen-mod
    geode build

`geode build` installs the mod into the game. The package is also in `build/`.

## Build without a local toolchain
Push this folder to a GitHub repository. The included workflow builds on Windows;
download the `.geode` from the run's artifacts and put it in `Geometry Dash/geode/mods/`.

## Use
1. In Discord: User Settings > Keybinds > add **Toggle Deafen** (e.g. Ctrl+Shift+F9).
2. In a level, pause and click the headphones button.
3. Click the keybind box, press the same combination, set the percent, press **Save**.

| Option | Meaning |
|---|---|
| Percent | `50` or `0.5` = 50%. `1` = 1%, `1.0` = 100%. |
| Auto restore | Press the key again on death, completion, restart or quit. |
| This level only | Save these options for this level. Off: they become the defaults and any override for this level is removed. |
| In practice | Also trigger in practice mode (off by default). |
| From StartPos | Also trigger when a StartPos is active (off by default). |

The keybind is shared by all levels.

## Behaviour and limits
- It triggers once per attempt, only when progress *crosses* the percent. Starting
  past it (StartPos, checkpoint) does nothing.
- With Auto restore off, it presses once and not again until you leave and re-enter
  the level, so a later attempt cannot accidentally undeafen you.
- Pausing does not undeafen. Platformer levels have no percent and are ignored.
- Discord's hotkey is a toggle and the mod cannot read Discord's state. If you are
  already deafened when it triggers, it will undeafen you.
- The key press also reaches the game and other programs: pick an unused combination.
- If Discord runs as administrator and GD does not, Windows blocks the key press.
- macOS, Android and iOS are not supported (no key simulation).

## Tests
    g++ -std=c++20 tests/test_core.cpp -o test_core && ./test_core

Optional, on Windows, checks that 8 real key events are sent (close Discord first):

    g++ -std=c++20 -static src/InputWindows.cpp tests/test_input_windows.cpp -o test_input && ./test_input

## In-game checklist
- [ ] Test button toggles Discord deafen
- [ ] Triggers at the percent, once
- [ ] Restores on death, completion, restart and quit
- [ ] Practice and StartPos follow their toggles
- [ ] Settings survive a game restart
