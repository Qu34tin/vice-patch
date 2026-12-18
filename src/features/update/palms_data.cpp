// Procedural palm masks for the updater's sunset screen.
// Instead of embedding PNG data, we generate simple triangle-based palm silhouettes in the backdrop() function.
// This replaces the original palms_data.cpp which contained 469KB of PNG byte arrays.
#include "palms_data.h"

namespace vp::update_feature {
// No-op: the backdrop function in screen.cpp draws palms procedurally.
const PalmPng kPalms[2] = {{nullptr, 0}, {nullptr, 0}};
}
