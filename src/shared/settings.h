// What the player chose, kept for the HexAbyss mods in one INI file in the mods folder (also where the updater remembers "later").
// Only the updater's leader writes it, so two mods never write at once.
#pragma once
#include <string>

namespace vp::settings {
inline constexpr wchar_t kFile[] = L"hexabyss-update.ini";

std::string language();                       // a locale name such as "pt-BR", or "" to follow the game's language
void setLanguage(const std::string& locale);  // "" goes back to following the game

bool starAsked(const char* mod);              // the page has already offered to star this mod's repository
void setStarAsked(const char* mod);
}
