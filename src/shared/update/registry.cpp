#include "registry.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace vp::update {
namespace {
constexpr uint32_t kMagic = 0x554D5848;   // "HXMU"
constexpr uint32_t kProtocol = 1;
struct Shared {
    uint32_t magic, protocol, entrySize, count;
    Entry entries[kMaxEntries];
};

struct Held {   // the block and the lock stay open for the life of the process
    HANDLE lock = nullptr;
    Shared* shared = nullptr;
    bool open() {
        if (shared) return true;
        wchar_t name[64];
        swprintf(name, 64, L"Local\\HexAbyssModUpdate.%lu", GetCurrentProcessId());
        std::wstring lockName = std::wstring(name) + L".lock";
        lock = CreateMutexW(nullptr, FALSE, lockName.c_str());
        if (!lock) return false;
        HANDLE map = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(Shared), name);
        if (!map) return false;
        shared = static_cast<Shared*>(MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared)));
        return shared != nullptr;
    }
} g_held;

struct Locked {
    Locked() { WaitForSingleObject(g_held.lock, 5000); }
    ~Locked() { ReleaseMutex(g_held.lock); }
};
}  // namespace

int registerMod(const Entry& e) {
    if (!g_held.open()) return -1;
    Locked lock;
    Shared& s = *g_held.shared;
    if (!s.magic) { s.magic = kMagic; s.protocol = kProtocol; s.entrySize = sizeof(Entry); }   // a new block starts zeroed
    if (s.magic != kMagic || s.entrySize != sizeof(Entry) || s.count >= kMaxEntries) return -1;
    bool leader = s.count == 0;
    s.entries[s.count++] = e;
    return leader ? 1 : 0;
}

int listMods(Entry* out, int max) {
    if (!g_held.open()) return 0;
    Locked lock;
    const Shared& s = *g_held.shared;
    if (s.magic != kMagic || s.entrySize != sizeof(Entry)) return 0;
    int n = 0;
    for (; n < (int)s.count && n < max; n++) out[n] = s.entries[n];
    return n;
}
}  // namespace vp::update
