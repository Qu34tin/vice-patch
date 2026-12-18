#define NOMINMAX
#include <algorithm>
using std::max;   // GDI+'s headers want these two names, and NOMINMAX keeps the macros away
using std::min;
#include "shared/ui.h"
#include "shared/pad.h"

using namespace Gdiplus;
using vp::Device;

namespace vp::ui {
// The game's condensed heading font is not on Windows; Bahnschrift's condensed cuts are the closest.
const FontFamily& headingFamily() {
    static FontFamily a(L"Bahnschrift SemiBold Condensed"), b(L"Bahnschrift Condensed"), c(L"Arial Narrow"), d(L"Segoe UI");
    return a.IsAvailable() ? a : b.IsAvailable() ? b : c.IsAvailable() ? c : d;
}

// One prompt of the bottom bar: its label, then the button's picture (a pad button or a key).
// Drawn from `right` leftwards; returns its left edge and sets `hit` to the area that answers a click.
double prompt(Graphics& g, double right, double cy, double s, const wchar_t* label, bool yes, Device device, bool playStation, RECT& hit, bool extra) {
    std::wstring up = label;
    CharUpperBuffW(up.data(), (DWORD)up.size());
    const FontFamily& fam = headingFamily();
    Font font(&fam, (REAL)(27 * s), FontStyleRegular, UnitPixel);
    SolidBrush white(Color(255, 255, 255, 255)), dark(Color(255, 31, 31, 45));

    double gw;
    if (device == Device::Pad) {
        gw = 29 * s;
        double x = right - gw, y = cy - gw / 2;
        g.FillEllipse(&white, (REAL)x, (REAL)y, (REAL)gw, (REAL)gw);
        Pen pen(Color(255, 31, 31, 45), (REAL)(3 * s));
        pen.SetStartCap(LineCapRound); pen.SetEndCap(LineCapRound);
        double mx = x + gw / 2, my = cy, r = 6.5 * s;
        if (!playStation) {   // Xbox: the button's letter, A to confirm and B to go back
            FontFamily seg(L"Segoe UI");
            Font letter(&seg, (REAL)(19 * s), FontStyleBold, UnitPixel);
            StringFormat mid;
            mid.SetAlignment(StringAlignmentCenter); mid.SetLineAlignment(StringAlignmentCenter);
            SolidBrush ink(Color(255, 31, 31, 45));
            g.DrawString(extra ? L"X" : yes ? L"A" : L"B", -1, &letter, RectF((REAL)x, (REAL)y, (REAL)gw, (REAL)gw), &mid, &ink);
        } else if (extra) {   // square: the pad's third button
            g.DrawRectangle(&pen, (REAL)(mx - r), (REAL)(my - r), (REAL)(2 * r), (REAL)(2 * r));
        } else if (yes) {   // cross: the pad's confirm button
            g.DrawLine(&pen, (REAL)(mx - r), (REAL)(my - r), (REAL)(mx + r), (REAL)(my + r));
            g.DrawLine(&pen, (REAL)(mx - r), (REAL)(my + r), (REAL)(mx + r), (REAL)(my - r));
        } else {     // circle: the pad's back button
            g.DrawEllipse(&pen, (REAL)(mx - r - 1 * s), (REAL)(my - r - 1 * s), (REAL)(2 * r + 2 * s), (REAL)(2 * r + 2 * s));
        }
    } else {
        FontFamily seg(L"Segoe UI");
        Font keyFont(&seg, (REAL)(17 * s), FontStyleBold, UnitPixel);
        const wchar_t* key = extra ? L"X" : yes ? L"Enter" : L"Esc";
        RectF box;
        g.MeasureString(key, -1, &keyFont, PointF(0, 0), &box);
        gw = std::max(32.0 * s, box.Width + 18 * s);
        double x = right - gw, h = 30 * s, y = cy - h / 2;
        Pen pen(Color(255, 255, 255, 255), (REAL)(2 * s));
        GraphicsPath path;
        double rad = 6 * s;
        path.AddArc((REAL)x, (REAL)y, (REAL)(2 * rad), (REAL)(2 * rad), 180, 90);
        path.AddArc((REAL)(x + gw - 2 * rad), (REAL)y, (REAL)(2 * rad), (REAL)(2 * rad), 270, 90);
        path.AddArc((REAL)(x + gw - 2 * rad), (REAL)(y + h - 2 * rad), (REAL)(2 * rad), (REAL)(2 * rad), 0, 90);
        path.AddArc((REAL)x, (REAL)(y + h - 2 * rad), (REAL)(2 * rad), (REAL)(2 * rad), 90, 90);
        path.CloseFigure();
        g.DrawPath(&pen, &path);
        StringFormat mid;
        mid.SetAlignment(StringAlignmentCenter); mid.SetLineAlignment(StringAlignmentCenter);
        g.DrawString(key, -1, &keyFont, RectF((REAL)x, (REAL)y, (REAL)gw, (REAL)h), &mid, &white);
    }
    RectF box;
    g.MeasureString(up.c_str(), -1, &font, PointF(0, 0), &box);
    double tw = box.Width - 8 * s;   // MeasureString pads the ends
    double tx = right - gw - 10 * s - tw;
    StringFormat fmt;
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetFormatFlags(StringFormatFlagsNoWrap | StringFormatFlagsNoClip);
    g.DrawString(up.c_str(), -1, &font, RectF((REAL)(tx - 4 * s), (REAL)(cy - 20 * s), (REAL)(tw + 16 * s), (REAL)(40 * s)), &fmt, &white);
    hit = {(LONG)(tx - 14 * s), (LONG)(cy - 26 * s), (LONG)(right + 14 * s), (LONG)(cy + 26 * s)};
    return tx;
}


Keys readKeys() {
    auto key = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    int dir = pad::direction();
    if (key(VK_UP) || key('W')) dir = -1;
    else if (!dir && (key(VK_DOWN) || key('S'))) dir = 1;
    int side = 0;
    if (key(VK_LEFT) || pad::down(pad::Button::LeftShoulder)) side = -1;
    else if (key(VK_RIGHT) || pad::down(pad::Button::RightShoulder)) side = 1;
    return {pad::down(pad::Button::South), pad::down(pad::Button::East), pad::down(pad::Button::West), key(VK_RETURN), key(VK_ESCAPE) || key(VK_BACK), key('X'), key(VK_LBUTTON), dir, side};
}
}  // namespace vp::ui
