// Simulated game host so the DLL builds and runs without Vodka: a fake image, a toggleable pause menu, and a
// title screen that passes after a short while. Replace this with the real memory reads for a live game.
#include "shared/game.h"
#include <windows.h>
#include "shared/log.h"

namespace {
uintptr_t g_base = 0x140000000ull;
bool g_pauseMenu = false;
bool g_started = false;
ULONGLONG g_startedAt = 0;

// Simulate the title screen passing once, then the pause menu opening/closing on F1.
void pumpInput() {
    if (GetAsyncKeyState(VK_F1) & 0x8000) g_pauseMenu = true;
    if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) g_pauseMenu = false;
    if (!g_started && GetAsyncKeyState(VK_SPACE) & 0x8000) g_started = true;
}
}

namespace game {
uintptr_t base() { return g_base; }
uintptr_t hudComponent(uint32_t) { return g_base + 0x1000; }
bool attach() {
    if (!g_base) return false;
    vp::log("simulated game image at %p", reinterpret_cast<void*>(g_base));
    return true;
}
bool read(State& s) {
    pumpInput();
    if (!g_started) {
        // title screen: everything paused, no menu
        s.frontend = 1; s.userPause = 0; s.menuPause = 0; s.sysPause = 0; s.extraPause = 0;
        s.hudPause = 0; s.hudShop = 0;
        return true;
    }
    s.frontend = 0;
    s.userPause = g_pauseMenu ? 1 : 0;
    s.menuPause = g_pauseMenu ? 1 : 0;
    s.sysPause = g_pauseMenu ? 1 : 0;
    s.extraPause = 0;
    s.hudPause = g_pauseMenu ? 1 : 0;
    s.hudShop = 0;
    return true;
}
bool pauseMenuOpen(const State& s) { return s.hudPause != 0; }
}  // namespace game
