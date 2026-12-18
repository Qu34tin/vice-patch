// Turns the game's own selected look of a pause menu row off and on again. Stub: no real pause menu widgets.
#pragma once

namespace vp::pausemenu {
bool listVisible();
bool alive();
bool known();
void explain();
void search();
bool deselect(int row);
void restore();
}
