// What the exit feature draws over the game: our pause menu row, in a transparent window that never takes focus.
// The question that follows is shared/question.h.
#pragma once
#include <windows.h>
#include "strings.h"

namespace vp::exit_game::overlay {
bool init();   // creates the windows on the calling thread

// Our row under the game's last one, drawn selected (the game's white bar) or plain.
void listShow(HWND game, const strings::Text& text, bool selected);
void listHide();
bool rowContains(HWND game, POINT screen);   // the point is over our row (the list takes no input itself)
}
