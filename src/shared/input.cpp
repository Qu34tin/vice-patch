#include "shared/input.h"
#include <windows.h>
#include "shared/pad.h"

namespace {
vp::Device g_device = vp::Device::KeyboardMouse;
DWORD g_lastKbm;
uint64_t g_lastPad;
bool g_started;
volatile bool g_hidePointer;
}

namespace vp {
void updateInput() {
    LASTINPUTINFO li{sizeof li, 0};
    GetLastInputInfo(&li);
    uint64_t sig = pad::signature();
    if (!g_started) { g_started = true; g_lastKbm = li.dwTime; g_lastPad = sig; return; }
    bool kbm = li.dwTime != g_lastKbm, padMoved = sig != g_lastPad;
    g_lastKbm = li.dwTime;
    g_lastPad = sig;
    if (padMoved) g_device = Device::Pad;
    else if (kbm) g_device = Device::KeyboardMouse;
}
Device lastDevice() { return g_device; }
void hidePointer(bool on) { g_hidePointer = on; }
bool pointerHidden() { return g_hidePointer; }
}
