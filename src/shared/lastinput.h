// Tells Vodka which kind of input was used last, so the game's button prompts follow it. Stub.
#pragma once

namespace vp::lastinput {
enum Kind { KeyboardMouse = 1, Pad = 2, PlayStationPad = 3 };
void watch();
void note(Kind kind);
}
