#include "shared/log.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

namespace {
FILE* g_log;
std::wstring g_dir;
}

namespace vp {
const std::wstring& logDirectory() { return g_dir; }
// The last run's log is kept as VicePatch.previous.log, so a test that needs two runs leaves both.
void openLog(const wchar_t* dir) {
    g_dir = dir;
    std::wstring file = g_dir + L"VicePatch.log";
    MoveFileExW(file.c_str(), (g_dir + L"VicePatch.previous.log").c_str(), MOVEFILE_REPLACE_EXISTING);
    g_log = _wfopen(file.c_str(), L"w");
}

void log(const char* fmt, ...) {
    if (!g_log) return;
    va_list a;
    va_start(a, fmt);
    fprintf(g_log, "[%8llu] ", GetTickCount64());
    vfprintf(g_log, fmt, a);
    fputc('\n', g_log);
    fflush(g_log);
    va_end(a);
}
}  // namespace vp
