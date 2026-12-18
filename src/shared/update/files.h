// Putting new files in place while the old ones may be loaded. Windows will not overwrite or delete a loaded DLL, but it will
// rename one, so the old file is renamed to <name>.old, the new one takes its name, and the .old goes at the next start.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace vp::update {
struct NewFile {
    std::wstring name;   // the file's name in the folder, no path
    std::vector<uint8_t> data;
};
bool safeFileName(const std::string& name);   // letters, digits and . _ - only, no folders, not ending in .old or .new
// Writes every file as <name>.new, then swaps them all in. If anything fails, what was done is undone and nothing has changed.
bool replaceFiles(const std::wstring& dir, const std::vector<NewFile>& files, std::string& error);
void removeLeftovers(const std::wstring& dir, const wchar_t* const* names);   // deletes <name>.old for each name in a null-ended list
}
