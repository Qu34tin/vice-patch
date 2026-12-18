// Hides the mouse pointer while the last input came from a pad, and brings it back at the next keyboard or mouse input
// (see README.md in this folder).
#include "pad_cursor.h"
#include <atomic>
#include "shared/log.h"

namespace vp::pad_cursor {
namespace {
std::atomic<bool> g_hide;
HHOOK g_hook;

// Runs on the game window's own thread, after the window has dealt with a message. The pointer is set again there,
// because the game sets the arrow each time Windows asks which cursor to show.
LRESULT CALLBACK afterMessage(int code, WPARAM wParam, LPARAM lParam) {
    if (code >= 0 && g_hide) {
        const CWPRETSTRUCT* m = reinterpret_cast<const CWPRETSTRUCT*>(lParam);
        if (m->message == WM_SETCURSOR && LOWORD(m->lParam) == HTCLIENT) SetCursor(nullptr);
    }
    return CallNextHookEx(g_hook, code, wParam, lParam);
}

bool init() { return true; }

void tick(const Context& c) {
    if (!c.window) return;
    if (!g_hook) {
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&afterMessage), &self);
        g_hook = SetWindowsHookExW(WH_CALLWNDPROCRET, afterMessage, self, GetWindowThreadProcessId(c.window, nullptr));
        if (!g_hook) { log("pad-cursor: the hook could not be set (error %lu)", GetLastError()); return; }
        log("pad-cursor: hooked the game window's thread");
    }
    bool hide = c.device == Device::Pad || pointerHidden();
    if (hide == g_hide) return;
    g_hide = hide;
    // Ask the window which cursor to show right now, so the change does not wait for the next mouse move.
    DWORD_PTR ignored;
    SendMessageTimeoutW(c.window, WM_SETCURSOR, reinterpret_cast<WPARAM>(c.window), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE),
                        SMTO_ABORTIFHUNG, 100, &ignored);
    log("pad-cursor: pointer %s", hide ? "hidden (pad in use)" : "shown (keyboard or mouse in use)");
}
}  // namespace

const Feature feature = {"pad-cursor", init, tick, nullptr, nullptr, true};   // in the first block: the pointer must stay hidden over the updater's page too
}  // namespace vp::pad_cursor
