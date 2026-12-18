// Stub: no Vodka byte to find in this standalone build.
#include "lastinput.h"
#include "log.h"

namespace vp::lastinput {
void watch() {}
void note(Kind) { vp::log("lastinput: stub - no Vodka byte"); }
}
