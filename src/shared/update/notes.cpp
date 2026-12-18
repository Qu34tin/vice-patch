#include "notes.h"
#include <cctype>

namespace vp::update {
std::string pickNote(const Notes& notes, const std::string& locale) {
    auto lower = [](std::string t) { for (char& c : t) c = (char)tolower((unsigned char)c); return t; };
    auto primary = [&](const std::string& t) { return lower(t.substr(0, t.find('-'))); };
    std::string want = lower(locale);
    for (const auto& n : notes) if (lower(n.first) == want) return n.second;
    for (const auto& n : notes) if (!n.first.empty() && primary(n.first) == primary(locale)) return n.second;
    for (const auto& n : notes) if (primary(n.first) == "en") return n.second;
    for (const auto& n : notes) if (n.first.empty()) return n.second;
    return notes.empty() ? std::string() : notes[0].second;
}
}  // namespace vp::update
