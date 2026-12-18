// Stub: no real game image to hook in this standalone build.
#include "shared/hook.h"
#include "shared/log.h"

namespace vp::hook {
bool install(uintptr_t, const uint8_t*, size_t, void*, void**) {
    vp::log("hook: stub - no game image to hook");
    return false;
}
}
