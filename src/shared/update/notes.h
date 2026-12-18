// The release notes in a manifest: one text, or one per locale.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace vp::update {
using Notes = std::vector<std::pair<std::string, std::string>>;   // locale ("" for a text meant for everyone) and the text, UTF-8
std::string pickNote(const Notes& notes, const std::string& locale);   // the one in the player's language, else English, else the first
}
