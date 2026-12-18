// The language the game shows, read from its own memory (see gamelang.cpp).
#pragma once

namespace vp::gamelang {
void start();               // looks for the pause menu's text on a worker thread; call while the pause menu is open, each time it opens; a search already running is not started again
const wchar_t* detected();  // a locale such as L"pt-BR", or null until the text was found
}
