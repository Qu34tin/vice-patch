// Stub: no pads in this standalone build.
#include "shared/pad.h"

namespace vp::pad {
bool playStation() { return false; }
std::string describe() { return " stub: no pads"; }
bool connected() { return false; }
bool down(Button) { return false; }
int direction() { return 0; }
uint64_t signature() { return 0; }
}
