#pragma once
#include <windows.h>

namespace vp {
HWND gameWindow();   // the biggest visible window of this process that is not ours (not made on the mod's thread)
}
