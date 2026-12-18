// Drawing and reading input the way the game's own screens do, for the mod's panels and screens: its condensed heading font,
// a prompt of the bottom bar (a label and a pad button or a key), and the keys and buttons that answer them.
// Include after <algorithm> with `using std::max; using std::min;`, which GDI+'s headers need.
#pragma once
#include <windows.h>
#include <gdiplus.h>
#include "shared/input.h"

namespace vp::ui {
const Gdiplus::FontFamily& headingFamily();   // Bahnschrift's condensed cuts are the closest to the game's heading font

// One prompt of the bottom bar, drawn from `right` leftwards: the label, then the button (a pad button or a key).
// `yes` is the confirm prompt, otherwise the back one; `extra` makes it the third kind (X on a pad, the X key). Returns the left edge and sets `hit` to the area that answers a click.
double prompt(Gdiplus::Graphics& g, double right, double cy, double s, const wchar_t* label, bool yes, Device device, bool playStation, RECT& hit, bool extra = false);

struct Keys { bool south, east, west, enter, back, extra, click; int dir; int side; };   // held now; dir is -1 up, 1 down, 0 neither; side is -1 for the left arrow or the left shoulder button, 1 for the right ones
Keys readKeys();
}
