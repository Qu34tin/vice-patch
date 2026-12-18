#include "settings.h"
#include <windows.h>
#include <cstring>
#include "shared/log.h"

namespace vp::settings {
namespace {
std::wstring file() { return logDirectory() + kFile; }
bool safeLocale(const std::string& s) {
    if (s.size() > 16) return false;
    for (char c : s) if (!(isalnum((unsigned char)c) || c == '-')) return false;
    return true;
}
}  // namespace

std::string language() {
    wchar_t buf[32];
    GetPrivateProfileStringW(L"HexAbyss", L"language", L"", buf, 32, file().c_str());
    std::string s;
    for (const wchar_t* p = buf; *p; p++) s += (*p < 128) ? (char)*p : '?';
    return safeLocale(s) ? s : "";   // the file is the player's to edit: anything odd counts as not set
}

void setLanguage(const std::string& locale) {
    if (!safeLocale(locale)) return;
    std::wstring w(locale.begin(), locale.end());
    WritePrivateProfileStringW(L"HexAbyss", L"language", w.empty() ? nullptr : w.c_str(), file().c_str());
}
bool starAsked(const char* mod) {
    std::wstring section(mod, mod + strlen(mod));
    return GetPrivateProfileIntW(section.c_str(), L"star", 0, file().c_str()) == 1;
}

void setStarAsked(const char* mod) {
    std::wstring section(mod, mod + strlen(mod));
    WritePrivateProfileStringW(section.c_str(), L"star", L"1", file().c_str());
}
}  // namespace vp::settings
