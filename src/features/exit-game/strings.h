#pragma once

namespace vp::exit_game::strings {
struct Text {
    const wchar_t* row;     // the pause menu row
    const wchar_t* title;   // the question
    const wchar_t* body;
    const wchar_t* yes;
    const wchar_t* no;
    const wchar_t* items[6];   // the pause menu's own entries: map, game, store, help, photo studio, settings
};
const Text& get(const wchar_t* locale);   // in the game's language, English when there is no match
}
