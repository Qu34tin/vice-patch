#define NOMINMAX
#include <algorithm>
using std::max;   // GDI+'s headers want these two names, and NOMINMAX keeps the macros away
using std::min;
#include "shared/question.h"
#include <cstdint>
#include <string>
#include "shared/inputblock.h"
#include "shared/layered.h"
#include "shared/pad.h"
#include "shared/ui.h"

using namespace Gdiplus;
using vp::Device;
using vp::layered::Win;

namespace {
// The panel the game puts at the bottom of its screens for a question (the save and load dialogs), in 1080p units.
constexpr double kPanelY = 757;

Win g_dlg;
ULONG_PTR g_gdip;
int g_click;
bool g_ps;   // the pad is a PlayStation one: its prompts are shapes, an Xbox pad's are letters
bool g_padInUse;   // the panel was opened from a pad, so the pointer stays hidden over it
bool g_open;
RECT g_yes, g_no;   // the prompts of the panel, in the panel's own coordinates
std::wstring g_title, g_body, g_yesText, g_noText;
bool g_hasYes, g_hasNo;
vp::ui::Keys g_prev;

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: {
        POINT p{(short)LOWORD(l), (short)HIWORD(l)};
        if (PtInRect(&g_yes, p)) g_click = 1;
        else if (PtInRect(&g_no, p)) g_click = 2;
        return 0;
    }
    case WM_SETCURSOR: SetCursor(g_padInUse ? nullptr : LoadCursor(nullptr, IDC_ARROW)); return TRUE;
    }
    return DefWindowProcW(h, m, w, l);
}


void renderDialog(Bitmap& bmp, int w, int h, double s, Device device) {
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAlias);
    g.Clear(Color(255, 31, 31, 45));
    Pen line(Color(255, 78, 70, 96), (REAL)std::max(1.0, s));
    g.DrawLine(&line, 0, 0, w, 0);

    // The heading, with the pink rule under it.
    std::wstring title = g_title;
    CharUpperBuffW(title.data(), (DWORD)title.size());
    Font head(&vp::ui::headingFamily(), (REAL)(52 * s), FontStyleRegular, UnitPixel);
    SolidBrush white(Color(255, 255, 255, 255));
    StringFormat left;
    left.SetLineAlignment(StringAlignmentCenter);
    left.SetFormatFlags(StringFormatFlagsNoWrap);
    g.DrawString(title.c_str(), -1, &head, RectF((REAL)(67 * s), (REAL)(61 * s), (REAL)(w - 134 * s), (REAL)(80 * s)), &left, &white);
    LinearGradientBrush rule(PointF((REAL)(66 * s), 0), PointF((REAL)(720 * s), 0), Color(255, 240, 110, 160), Color(0, 240, 110, 160));
    g.FillRectangle(&rule, (REAL)(66 * s), (REAL)(144 * s), (REAL)(654 * s), (REAL)(std::max(2.0, 2 * s)));

    FontFamily body(L"Segoe UI");
    Font bodyFont(&body, (REAL)(27 * s), FontStyleRegular, UnitPixel);
    SolidBrush text(Color(255, 236, 236, 242));
    g.DrawString(g_body.c_str(), -1, &bodyFont, RectF((REAL)(67 * s), (REAL)(170 * s), (REAL)(std::min(w - 134 * s, 940 * s)), (REAL)(110 * s)), nullptr, &text);

    // The bottom bar: "yes" then "no", at the right as in the game's other questions.
    double cy = (1031 - kPanelY) * s, right = w - 49 * s;
    double at = right;
    g_yes = g_no = RECT{};
    if (g_hasNo) at = vp::ui::prompt(g, at, cy, s, g_noText.c_str(), false, device, g_ps, g_no) - 26 * s;
    if (g_hasYes) vp::ui::prompt(g, at, cy, s, g_yesText.c_str(), true, device, g_ps, g_yes);
}

}  // namespace

namespace vp::question {
bool init() {
    if (g_dlg.hwnd) return true;   // two features may ask for it
    GdiplusStartupInput in;
    if (GdiplusStartup(&g_gdip, &in, nullptr) != Ok) return false;
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"VicePatchQuestion";
    RegisterClassW(&wc);
    g_dlg.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"VicePatchQuestion", L"Vice Patch",
                                 WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    return g_dlg.hwnd != nullptr;
}

bool isOpen() { return g_open; }

void open(const Text& t) {
    g_title = t.title;
    g_body = t.body;
    g_hasYes = t.yes != nullptr;
    g_hasNo = t.no != nullptr;
    g_yesText = t.yes ? t.yes : L"";
    g_noText = t.no ? t.no : L"";
    g_dlg.key.clear();
    g_click = 0;
    g_prev = ui::readKeys();   // what is held now opened the question, and does not answer it
    g_open = true;
    inputblock::install();
    inputblock::hold(true);
}

Answer poll(HWND game, Device device) {
    if (!g_open) return Answer::None;
    int x, y, w, h;
    double s;
    if (layered::place(game, 0, kPanelY, 0, 0, true, x, y, w, h, s)) {
        g_padInUse = device == Device::Pad;
        bool ps = pad::playStation();
        if (ps != g_ps) { g_ps = ps; g_dlg.key.clear(); }
        if (!g_dlg.shown || g_dlg.x != x || g_dlg.y != y || g_dlg.w != w || g_dlg.h != h) {
            SetWindowPos(g_dlg.hwnd, HWND_TOPMOST, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            g_dlg.key.clear();
        }
        g_dlg.x = x; g_dlg.y = y; g_dlg.w = w; g_dlg.h = h;
        wchar_t scale[48];
        swprintf(scale, 48, L"%.3f|%d|%d|", s, (int)device, (int)ps);
        std::wstring key = std::wstring(scale) + g_title + L"|" + g_body + L"|" + g_yesText + L"|" + g_noText;
        if (key != g_dlg.key) {
            Bitmap bmp(w, h, PixelFormat32bppPARGB);
            renderDialog(bmp, w, h, s, device);
            layered::blit(g_dlg, bmp);
            g_dlg.key = key;
        }
        g_dlg.shown = true;
    }
    ui::Keys k = ui::readKeys(), was = g_prev;
    g_prev = k;
    int click = g_click;
    g_click = 0;
    if (click == 1 || (k.south && !was.south) || (k.enter && !was.enter)) return Answer::Yes;
    if (click == 2 || (k.east && !was.east) || (k.back && !was.back)) return Answer::No;
    return Answer::None;
}

void close() {
    if (!g_open) return;
    g_open = false;
    if (g_dlg.shown) ShowWindow(g_dlg.hwnd, SW_HIDE);
    g_dlg.shown = false;
    g_click = 0;
    inputblock::hold(false);
}
}  // namespace vp::question
