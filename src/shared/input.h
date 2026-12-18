// Which kind of input the player used last, as the game itself switches its button prompts between pad and keyboard.
#pragma once

namespace vp {
enum class Device { KeyboardMouse, Pad };
void updateInput();       // once per tick
Device lastDevice();
void hidePointer(bool on);   // a feature asks for the pointer to stay hidden whatever the device
bool pointerHidden();
}
