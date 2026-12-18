// A small inline hook for functions of the game, to run code on the game's own threads. The target's first bytes are
// checked against the build's before anything is written.
#pragma once
#include <cstddef>
#include <cstdint>

namespace vp::hook {
// Redirects `target` to `detour` (same signature; four integer arguments are passed through). `original` receives a
// function that runs the target's own code. `stolen` is the length of the whole instructions at the start of the target
// (at least 5, and with nothing that depends on its own address); `expected` are those bytes.
bool install(uintptr_t target, const uint8_t* expected, size_t stolen, void* detour, void** original);
}
