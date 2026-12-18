#include "files.h"
#include <windows.h>

namespace vp::update {
namespace {
bool exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

bool write(const std::wstring& path, const std::vector<uint8_t>& data) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    bool ok = data.size() <= 0xFFFFFFFFu && WriteFile(f, data.data(), (DWORD)data.size(), &wrote, nullptr) && wrote == data.size() && FlushFileBuffers(f);
    CloseHandle(f);
    if (!ok) DeleteFileW(path.c_str());
    return ok;
}
}  // namespace

bool safeFileName(const std::string& name) {
    if (name.empty() || name.size() > 64 || name[0] == '.') return false;
    for (char c : name)
        if (!(isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-')) return false;
    auto ends = [&](const char* tail) { size_t n = strlen(tail); return name.size() >= n && !name.compare(name.size() - n, n, tail); };
    return !ends(".old") && !ends(".new");
}

bool replaceFiles(const std::wstring& dir, const std::vector<NewFile>& files, std::string& error) {
    auto path = [&](const NewFile& f, const wchar_t* tail) { return dir + f.name + tail; };
    auto dropStaged = [&] { for (const NewFile& f : files) DeleteFileW(path(f, L".new").c_str()); };
    for (const NewFile& f : files)
        if (!write(path(f, L".new"), f.data)) { error = "could not write a new file"; dropStaged(); return false; }

    size_t swapped = 0;   // files whose old copy is already renamed
    for (; swapped < files.size(); swapped++) {
        const NewFile& f = files[swapped];
        DeleteFileW(path(f, L".old").c_str());   // one left by an earlier update; fails while that game is still running, and then the rename below says so
        bool had = exists(path(f, L""));
        if (had && !MoveFileExW(path(f, L"").c_str(), path(f, L".old").c_str(), 0)) { error = "could not rename a file in use"; break; }
        if (!MoveFileExW(path(f, L".new").c_str(), path(f, L"").c_str(), 0)) {
            if (had) MoveFileExW(path(f, L".old").c_str(), path(f, L"").c_str(), 0);
            error = "could not put a new file in place";
            break;
        }
    }
    if (swapped == files.size()) return true;

    // Undo: the files before the failed one have their new copy in place and the old one renamed.
    for (size_t i = 0; i < swapped; i++) {
        DeleteFileW(path(files[i], L"").c_str());
        MoveFileExW(path(files[i], L".old").c_str(), path(files[i], L"").c_str(), 0);
    }
    dropStaged();
    return false;
}

void removeLeftovers(const std::wstring& dir, const wchar_t* const* names) {
    for (; names && *names; names++) DeleteFileW((dir + *names + L".old").c_str());
}
}  // namespace vp::update
