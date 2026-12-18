// Updating a mod from inside the game (see docs/UPDATING.md). A mod calls start() once. Of the mods in the process that carry this
// module, the first to start is the leader: after a pause it reads each mod's signed manifest from the latest release of its
// repository and, if one is newer, offers the update; the host asks the player and calls accept(). The host draws the question.
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "notes.h"

namespace vp::update {
struct Mod {
    const char* name;                // "Vice Patch", also what the manifest must say
    const char* repo;                // "HexAbyss/vice-patch"
    const char* version;             // the installed version
    std::wstring dir;                // the folder its files are in, with a trailing backslash
    const wchar_t* const* files;     // null-ended list of the file names the mod ships, to clear what an earlier update left
    uint8_t key[64];                 // the public key its releases are signed with
};

enum class State { Idle, Checking, Ready, Installing, Finished };
struct Offer { std::string name, from, to; Notes notes; int files; size_t bytes; };   // notes: a few lines about the release, may be empty
struct Outcome { std::string name; bool ok; };

void start(const Mod& mod);
bool isLeader();
bool checked();                      // nothing more will come from the check: it is over, or this mod is not the one checking
State state();                       // Ready: offers() has something to ask about. Finished: outcomes() says how it went
std::vector<Offer> offers();
std::vector<Outcome> outcomes();
double progress();                   // 0 to 1: how much of the mod being installed has arrived
void accept();                       // installs every offer on a worker thread
void later();                        // asks again in a day at the earliest
}
