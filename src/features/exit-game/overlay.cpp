#define NOMINMAX
#include <algorithm>
using std::max;   // GDI+'s headers want these two names, and NOMINMAX keeps the macros away
using std::min;
#include "overlay.h"
#include "shared/layered.h"
#include <cstdint>
#include <string>

using namespace Gdiplus;
using vp::layered::Win;
namespace strings = vp::exit_game::strings;

namespace {
// The pause menu's layout at 1080p: rows 64 px high and 72 px apart, the game's six and ours as the seventh.
constexpr double kRowX = 32, kRowW = 480, kRowH = 64, kRowStep = 72, kFirstRowY = 216;
constexpr int kRows = 7;

Win g_list;
ULONG_PTR g_gdip;

// The row is click-through (the list takes no input of its own), so it only needs to stay out of the way.
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(h, m, w, l);
}

// The exit icon: a bracket with an arrow leaving it, a 28 px mark inside the row's 64 px, in 1080p units.
void drawIcon(Graphics& g, double s, const Color& ink) {
    Pen pen(ink, (REAL)(2.2 * s));
    pen.SetLineJoin(LineJoinRound); pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
    auto P = [&](double x, double y) { return PointF((REAL)(x * s), (REAL)(y * s)); };
    PointF bracket[] = {P(28, 20), P(18, 20), P(18, 44), P(28, 44)}, shaft[] = {P(24, 32), P(46, 32)}, head[] = {P(40, 26), P(46, 32), P(40, 38)};
    g.DrawLines(&pen, bracket, 4); g.DrawLines(&pen, shaft, 2); g.DrawLines(&pen, head, 3);
}

// One row at (0, 0) of the graphics' own coordinates; the selected one is drawn as the game draws its selected row.
void renderRow(Graphics& g, int w, int h, double s, const wchar_t* text, bool selected) {
    Color ink = selected ? Color(255, 28, 28, 38) : Color(255, 255, 255, 255);
    if (selected) {   // white fading to grey
        LinearGradientBrush grad(Point(0, 0), Point(w, 0), Color(255, 255, 255, 255), Color(255, 110, 110, 122));
        Color mid[3] = {Color(255, 255, 255, 255), Color(255, 235, 235, 240), Color(255, 110, 110, 122)};
        REAL pos[3] = {0.0f, 0.35f, 1.0f};
        grad.SetInterpolationColors(mid, pos, 3);
        g.FillRectangle(&grad, 0, 0, w, h);
    }
    drawIcon(g, s, ink);
    FontFamily fam(L"Segoe UI");
    Font font(&fam, (REAL)(25 * s), FontStyleRegular, UnitPixel);
    StringFormat fmt;
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush brush(ink);
    g.DrawString(text, -1, &font, RectF((REAL)(57 * s), 0, (REAL)(w - 57 * s), (REAL)h), &fmt, &brush);
}

}  // namespace

namespace vp::exit_game::overlay {
bool init() {
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdip, &in, nullptr) != Ok) return false;
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"VicePatchOverlay";
    RegisterClassW(&wc);
    g_list.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT, L"VicePatchOverlay",
                                  L"Vice Patch", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    return g_list.hwnd != nullptr;   // it shows in screenshots: the row sits below the game's own, where the selection probe does not look
}

// Our row, in the seventh place under the game's six. It has no background of its own: unselected it is just the icon and the
// text over the game's panel, selected it is the game's white bar.
void listShow(HWND game, const strings::Text& t, bool selected) {
    int x, y, w, h;
    double s;
    if (!layered::place(game, kRowX, kFirstRowY + kRowStep * (kRows - 1), kRowW, kRowH, false, x, y, w, h, s) || w < 50 || h < 20) return;
    wchar_t buf[96];
    swprintf(buf, 96, L"%.3f|%d|%d|", s, selected, w);
    std::wstring key = std::wstring(buf) + t.row;
    if (!g_list.shown || g_list.x != x || g_list.y != y || g_list.w != w || g_list.h != h) {
        SetWindowPos(g_list.hwnd, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        g_list.key.clear();
    }
    g_list.x = x; g_list.y = y; g_list.w = w; g_list.h = h;
    if (key != g_list.key) {
        Bitmap bmp(w, h, PixelFormat32bppPARGB);
        {
            Graphics g(&bmp);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAlias);
            renderRow(g, w, h, s, t.row, selected);
        }
        layered::blit(g_list, bmp);
        g_list.key = key;
    }
    g_list.shown = true;
}

void listHide() {
    if (g_list.shown) ShowWindow(g_list.hwnd, SW_HIDE);
    g_list.shown = false;
}

bool rowContains(HWND game, POINT screen) {
    int x, y, w, h;
    double s;
    return layered::place(game, kRowX, kFirstRowY + kRowStep * (kRows - 1), kRowW, kRowH, false, x, y, w, h, s) &&
           screen.x >= x && screen.x < x + w && screen.y >= y && screen.y < y + h;
}
}  // namespace vp::exit_game::overlay
