// Stub: no game input table to swap in this standalone build.
#include "shared/inputblock.h"
#include "shared/log.h"

namespace vp::inputblock {
void install(bool) { vp::log("inputblock: stub - no game input table"); }
void report() {}
void onGameRead(void (*)()) {}
void maskMove(bool, bool) {}
void press(unsigned) {}
void release() {}
void heartbeat() {}
void hold(bool) {}
void set(bool) {}
}
