// Mock: counts as started once the simulated game image is attached and Space has been pressed.
#include "gamestart.h"
#include "shared/game.h"
#include "shared/log.h"

namespace vp::gamestart {
bool g_started = false;
bool g_up = false;

void tick(const Context& c) {
    if (!g_started && game::base()) {
        g_started = true;
        g_up = false;
        vp::log("gamestart: the simulated game has started");
    }
}
bool started() { return g_started; }
bool titleUp() { return g_up; }
}
