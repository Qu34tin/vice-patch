// Version numbers like "1.2.3" or "1.2.3-alpha.1", with an optional leading v.
#pragma once
#include <string>

namespace vp::update {
bool validVersion(const std::string& v);
bool isNewer(const std::string& candidate, const std::string& installed);   // false when either is not a version
}
