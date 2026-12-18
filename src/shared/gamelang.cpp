// Mock: the game always shows English. In a live build this reads the pause-menu text from memory.
#include "gamelang.h"
#include <atomic>
#include "log.h"

namespace vp::gamelang {
namespace {
std::atomic<const wchar_t*> g_result{L"en-US"};
std::atomic<int> g_state{2};
}

void start() {}
const wchar_t* detected() { return g_result; }
}
