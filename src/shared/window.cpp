#include "shared/window.h"

namespace {
struct Find { DWORD pid, thread; HWND best; long area; };

BOOL CALLBACK pick(HWND w, LPARAM p) {
    Find* f = reinterpret_cast<Find*>(p);
    DWORD pid = 0, thread = GetWindowThreadProcessId(w, &pid);
    RECT r;
    if (pid != f->pid || thread == f->thread || !IsWindowVisible(w) || !GetClientRect(w, &r)) return TRUE;
    long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > f->area) f->best = w, f->area = area;
    return TRUE;
}
}  // namespace

namespace vp {
HWND gameWindow() {
    Find f{GetCurrentProcessId(), GetCurrentThreadId(), nullptr, 0};
    EnumWindows(pick, reinterpret_cast<LPARAM>(&f));
    return f.best;
}
}  // namespace vp
