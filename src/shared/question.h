// A question in the style of the game's own save and load questions: a dark panel at the bottom of the screen with a heading, a
// pink rule, a line of text and the yes and no prompts. It is a transparent window over the game that never takes focus, and
// while it is up the game gets no pad or keyboard input. The Exit game feature and the updater both use it.
#pragma once
#include <windows.h>
#include "shared/input.h"

namespace vp::question {
struct Text {
    const wchar_t* title;
    const wchar_t* body;
    const wchar_t* yes;   // null leaves the prompt out
    const wchar_t* no;
};
enum class Answer { None, Yes, No };

bool init();    // creates the window on the calling thread
bool isOpen();
void open(const Text& text);   // shows it, and hides the game's input from now until close()
// Call every tick while it is open: draws it (again if the window or the device changed) and reports an answer. Yes is the
// confirm button, Enter or a click on the prompt; No is back, Esc, Backspace or a click. A key already held when it opened does not answer.
Answer poll(HWND game, Device device);
void close();   // hides it and gives the game its input again
}
