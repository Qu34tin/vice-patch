// What the mod's transparent windows over the game share: where a part of the game's 1080p layout falls on screen, and putting a
// bitmap in a layered window. Include after <algorithm> with `using std::max; using std::min;`, which GDI+'s headers need.
#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <cmath>
#include <string>

namespace vp::layered {
constexpr double kRefH = 1080;

struct Win {
    HWND hwnd = nullptr;
    bool shown = false;
    int x = 0, y = 0, w = 0, h = 0;
    std::wstring key;   // what the bitmap shows; the bitmap is drawn again only when it changes
};

// Puts `bmp` in the window.
inline void blit(Win& win, Gdiplus::Bitmap& bmp) {
    HBITMAP hbm = nullptr;
    bmp.GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &hbm);
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, hbm);
    POINT src{0, 0};
    SIZE size{win.w, win.h};
    BLENDFUNCTION bf{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(win.hwnd, screen, nullptr, &size, mem, &src, 0, &bf, ULW_ALPHA);
    SelectObject(mem, old); DeleteObject(hbm); DeleteDC(mem); ReleaseDC(nullptr, screen);
}

// The window's rectangle on screen, and the scale of the game's 1080p layout in its window.
inline bool place(HWND game, double rx, double ry, double rw, double rh, bool fullWidth, int& x, int& y, int& w, int& h, double& s) {
    RECT cr;
    POINT origin{0, 0};
    if (!GetClientRect(game, &cr) || cr.bottom < 200) return false;
    ClientToScreen(game, &origin);
    s = cr.bottom / kRefH;
    x = origin.x + (int)std::lround(rx * s);
    y = origin.y + (int)std::lround(ry * s);
    w = fullWidth ? cr.right - (int)std::lround(rx * s) : (int)std::lround(rw * s);
    h = fullWidth ? cr.bottom - (int)std::lround(ry * s) : (int)std::lround(rh * s);
    return true;
}
}  // namespace vp::layered
