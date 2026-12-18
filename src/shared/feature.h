// What the loop hands to each feature, and what a feature has to be.
#pragma once
#include <windows.h>
#include <string>
#include "shared/game.h"
#include "shared/input.h"

namespace vp {
struct Context {
    game::State state;
    bool pauseMenuOpen;          // the game's pause menu is up
    HWND window;                 // the game's window, null if none
    bool focused;                // the game's window is in front
    Device device;               // the kind of input used last
    const std::wstring& locale;  // the game's language, such as "pt-BR"
    ULONGLONG now;               // GetTickCount64()
};

struct Feature {
    const char* name;
    bool (*init)();                 // once, before the first tick; false switches the feature off
    void (*tick)(const Context&);   // about 30 times a second, once the game is found
    void (*start)() = nullptr;      // once, when its block begins (see `first`); optional
    bool (*busy)() = nullptr;       // for a feature of the first block: true while the second block has to wait for it; optional
    bool first = false;             // the game's startup has two blocks. The first block begins when the game has started and holds the
                                    // rest back; the second begins when the first is no longer busy. The updater's page is in the first,
                                    // because the game's second loading screen covers anything of ours that is still up.
};
}  // namespace vp
