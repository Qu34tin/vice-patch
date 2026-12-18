// Keeps pad and keyboard input from the game while one of our own panels has it. Stub: nothing to hide without a real game.
#pragma once

namespace vp::inputblock {
void install(bool keepTrying = false);
void report();
void onGameRead(void (*fn)());
void maskMove(bool up, bool down);
void press(unsigned buttons);
void release();
void heartbeat();
void hold(bool on);
void set(bool on);
}
