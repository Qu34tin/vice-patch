// Procedural palm silhouettes for the updater's sunset screen (replaces the 469KB PNG data).
// The page's backdrop draws two palm shapes in code.
#pragma once
#include <cstddef>

namespace vp::update_feature {
struct PalmPng { const unsigned char* data; size_t size; };
extern const PalmPng kPalms[2];
}
