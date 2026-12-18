// Tells when the game has started, which is what begins the startup blocks (see main.cpp). The game has started when its title
// screen shows for the first time, or, if that never happens, a minute after its window appeared.
#pragma once
#include "shared/feature.h"

namespace vp::gamestart {
void tick(const Context& c);   // called by the loop before the features
bool started();
bool titleUp();                // the title screen is on the window right now
}
