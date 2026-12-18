// Reads the game's own state from memory. The addresses are those of one game build (the same build Vodka
// targets); the offsets were found by the Vodka project (https://github.com/skuza-oss/vodka, crates/larp-hle/src/mouselook.rs).
#pragma once
#include <cstdint>

namespace game {
struct State {
    uint8_t frontend, userPause, menuPause, sysPause;
    uint32_t extraPause;
    uint8_t hudPause, hudShop;   // the HUD components of the pause menu and the shop menu show
};
uintptr_t base();           // the game image, 0 until attach() works
bool attach();               // finds the game image and checks it is the supported build; call until true
bool read(State& s);
uintptr_t hudComponent(uint32_t hash);   // the HUD component object with that joaat hash, 0 when there is none
bool pauseMenuOpen(const State& s);
}
