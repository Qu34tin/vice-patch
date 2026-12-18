// How the mods that carry this module find each other inside the game's process, so only one of them checks for updates and asks.
// They share one named block of memory (named after the process); the first to register is the leader. The block only grows:
// a newer module keeps the old fields where they are, so mods built at different times still read each other.
#pragma once
#include <cstdint>

namespace vp::update {
struct Entry {
    char name[32];       // "Vice Patch"
    char repo[64];       // "HexAbyss/vice-patch"
    char version[32];    // the installed version
    wchar_t dir[260];    // the folder its files are in, with a trailing backslash
    uint8_t key[64];     // the public key its updates are signed with
};
constexpr int kMaxEntries = 16;

// Adds a mod. Returns 1 when it is the leader (the first in this process), 0 when it is not, -1 if the block could not be used.
int registerMod(const Entry& e);
int listMods(Entry* out, int max);   // every mod registered so far
}
