// Stub: no pause menu widgets to restyle in this standalone build.
#include "pausemenu.h"
#include "shared/log.h"

namespace vp::pausemenu {
bool listVisible() { return false; }
bool alive() { return false; }
bool known() { return false; }
void explain() { vp::log("pausemenu: stub - no pause menu"); }
void search() {}
bool deselect(int) { return false; }
void restore() {}
}
