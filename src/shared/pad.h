// Game pad input. Stub: no pads in this standalone build.
#pragma once
#include <cstdint>
#include <string>

namespace vp::pad {
enum class Button { South = 0, East = 1, West = 2, RightStick = 8, LeftShoulder = 9, RightShoulder = 10 };
bool playStation();
std::string describe();
bool connected();
bool down(Button b);
int direction();
uint64_t signature();
}
