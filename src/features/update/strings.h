#pragma once

namespace vp::update_feature::strings {
struct Text {
    const wchar_t* title;         // above the list
    const wchar_t* update;        // the yes prompt
    const wchar_t* later;         // the no prompt
    const wchar_t* installed;     // "Current version", before the version in use
    const wchar_t* newVersion;    // "Latest version"
    const wchar_t* doneBody;      // after the update
    const wchar_t* failBody;
    const wchar_t* closeGame;
    const wchar_t* keepPlaying;
    const wchar_t* star;          // the prompt that opens the repository to star it
};
const Text& get(const wchar_t* locale);   // in the game's language, English when there is no match

// The languages the player can pick: the ones Vodka offers for the game.
struct Lang { const wchar_t* code; const wchar_t* name; };   // name: in the language itself
int count();
const Lang& lang(int index);
int indexOf(const wchar_t* locale);       // the closest of them to a locale name, English when none
}
