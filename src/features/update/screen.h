// The updater's full-screen page: a sunset with palm silhouettes, and over it a card with the title, the list of mods on the left,
// the selected entry's details on the right and the prompts at the bottom right. It is a transparent window over the game's whole
// window that never takes focus; the feature that owns it keeps the game's input hidden (see update_feature.cpp).
#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "shared/input.h"

namespace vp::update_feature::screen {
enum class Tone { Plain, Waiting, Working, Done, Failed };   // what a row shows at its right: "!" (Plain, Waiting: an update is available), progress (Working), a check, a cross
struct Row { std::wstring name, right; Tone tone = Tone::Plain; double progress = 0; };   // right: only used by facts (the value next to the label)
struct View {
    std::wstring prefix, title;                      // the small tag ("Mods") and the large title above the list
    std::vector<Row> rows;
    int selected = 0;
    std::wstring detailTitle, detailNotes, message;
    std::vector<std::wstring> languages;             // the names of the languages that can be picked, shown as tabs at the bottom left
    int languageSelected = 0;
    std::vector<Row> facts;                          // label and value pairs under the entry's name (name = label, right = value)
    const wchar_t* yes = nullptr;                    // the prompts; null leaves one out
    const wchar_t* no = nullptr;
    const wchar_t* extra = nullptr;                  // a third prompt, to the left of the other two
};

bool init();                                         // creates the window on the calling thread
bool visible();
void show(HWND game, const View& view, Device device);   // draws it, again only when the view, the size or the device changed
void hide();
// What was clicked since the last call: 0 nothing, 1 the yes prompt, 2 the no prompt, 3 and 4 the previous and next language, 100 + n the n-th language tab, 5 the extra prompt, 10 + n the n-th row.
int click();
}
