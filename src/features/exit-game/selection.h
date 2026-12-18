// Tells which of the pause menu's entries is selected, by looking at the screen where the selection bar is.
#pragma once
#include <windows.h>

namespace vp::exit_game::selection {
constexpr int kRows = 6;   // the pause menu's own entries
int selectedRow(HWND game);   // 0..kRows-1, or -1 when the screen does not show exactly one selected row
}
