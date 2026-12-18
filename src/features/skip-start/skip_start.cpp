// Passes the title screen that waits for a click on "Player" (see README.md in this folder).
#include "skip_start.h"
#include "shared/gamestart.h"
#include "shared/input.h"
#include "shared/inputblock.h"
#include "shared/lastinput.h"
#include "shared/log.h"
#include "shared/pad.h"

namespace vp::skip_start {
namespace {
constexpr ULONGLONG kFlatMs = 1000;            // how long the screen must have been flat before the key is sent
constexpr ULONGLONG kRetryMs = 1500;           // the game may not be listening yet: the key is sent again after this
constexpr int kMaxTries = 12;
constexpr ULONGLONG kPadHoldMs = 150;          // how long the pad's A is held
constexpr unsigned kPadA = 0x4;                // A in the bits of Vodka's pad state

ULONGLONG g_flatSince, g_lastTry, g_padUntil;
int g_tries;

// The "Player" prompt of that screen is the Shift key, so Shift is pressed.
void pressShift() {
    INPUT in[2] = {};
    in[0].type = in[1].type = INPUT_KEYBOARD;
    in[0].ki.wScan = in[1].ki.wScan = 0x2A;
    in[0].ki.dwFlags = KEYEVENTF_SCANCODE;
    in[1].ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
    SendInput(1, &in[0], sizeof(INPUT));
    Sleep(80);
    SendInput(1, &in[1], sizeof(INPUT));
}

bool init() { return true; }

// The pad comes first: A is added to what the game reads from the pad. Without a pad the keyboard is used (and after a few
// tries it is used as well, in case the pad's A is not what the game was waiting for).
void tick(const Context& c) {
    lastinput::watch();
    if (g_padUntil && c.now >= g_padUntil) { inputblock::press(0); g_padUntil = 0; }
    bool up = gamestart::titleUp();
    hidePointer(up);   // the pointer has no use on this screen, whatever the input
    if (!up || g_tries >= kMaxTries) { g_flatSince = 0; return; }
    if (!g_flatSince) { g_flatSince = c.now; log("skip-start: the title screen is up"); }
    if (c.now - g_flatSince < kFlatMs || c.now - g_lastTry < kRetryMs) return;
    g_lastTry = c.now;
    g_tries++;
    bool pad = pad::connected();
    log("skip-start: pressing %s (try %d)", pad ? "A on the pad" : "Shift", g_tries);
    if (pad) {
        // Vodka never sees the A added here, so it would keep the prompts of the title screen: say which pad this is.
        lastinput::note(pad::playStation() ? lastinput::PlayStationPad : lastinput::Pad);
        inputblock::install();
        inputblock::press(kPadA);
        g_padUntil = c.now + kPadHoldMs;
    }
    if (!pad || g_tries > 4) pressShift();
}
}  // namespace

const Feature feature = {"skip-start", init, tick};
}  // namespace vp::skip_start
