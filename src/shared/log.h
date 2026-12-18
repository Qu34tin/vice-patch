// The log file, VicePatch.log, next to the DLL.
#pragma once
#include <string>
namespace vp {
void openLog(const wchar_t* dir);
const std::wstring& logDirectory();   // the folder of the DLL, with a trailing slash
void log(const char* fmt, ...);
}
