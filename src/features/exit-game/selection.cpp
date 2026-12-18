#include "selection.h"
#include "shared/log.h"

namespace vp::exit_game::selection {
int selectedRow(HWND game) {
    RECT rc;
    POINT origin{0, 0};
    if (!GetClientRect(game, &rc) || !ClientToScreen(game, &origin) || rc.bottom < 100) return -1;
    double scale = rc.bottom / 1080.0;
    HDC screen = GetDC(nullptr);
    if (!screen) return -1;
    int lit = 0, last = -1;
    for (int i = 0; i < kRows; i++) {
        // The bar is white on the selected row; a point at its left edge, before the icon, sees only the bar.
        COLORREF c = GetPixel(screen, origin.x + (int)(38 * scale), origin.y + (int)((248 + 72 * i) * scale));
        if (c != CLR_INVALID && (GetRValue(c) + GetGValue(c) + GetBValue(c)) / 3 > 200) { lit++; last = i; }
    }
    ReleaseDC(nullptr, screen);
    static int shown = -2;
    int now = lit == 1 ? last : -1;
    if (now != shown) { shown = now; log("exit-game: the game's selected row is %d", now); }
    return now;
}
}  // namespace vp::exit_game::selection
