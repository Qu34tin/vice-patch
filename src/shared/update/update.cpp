#include "update.h"
#include "shared/settings.h"
#include <windows.h>
#include <atomic>
#include <ctime>
#include <mutex>
#include "crypto.h"
#include "files.h"
#include "http.h"
#include "json.h"
#include "registry.h"
#include "shared/log.h"
#include "version.h"

namespace vp::update {
namespace {
constexpr DWORD kStartDelayMs = 1000;        // the other mods have registered by then
constexpr size_t kMaxManifest = 64 * 1024, kMaxFile = 64 * 1024 * 1024;
constexpr long long kLaterSeconds = 24 * 60 * 60;
constexpr wchar_t kOffSwitch[] = L"hexabyss-update.off";   // a file with this name in the mods folder turns the checks off

struct FileInfo { std::string name, asset, sha256; size_t size; };
struct Pending { Entry mod; std::string version, tag; Notes notes; std::vector<FileInfo> files; };

std::atomic<State> g_state{State::Idle};
std::atomic<bool> g_leader{false};
std::atomic<size_t> g_got{0}, g_doneBytes{0}, g_totalBytes{1};   // the mod being installed: bytes of the file arriving, of the files finished, and all of them
std::atomic<bool> g_checked{false};   // the leader's check is over, with or without an offer
std::mutex g_lock;           // guards g_pending and g_outcomes
std::vector<Pending> g_pending;
std::vector<Outcome> g_outcomes;

bool safeRepo(const std::string& r) {
    size_t slash = r.find('/');
    if (slash == std::string::npos || !slash || slash + 1 >= r.size() || r.find('/', slash + 1) != std::string::npos) return false;
    for (char c : r) if (!(isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-' || c == '/')) return false;
    return true;
}

bool lowerHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }   // everything here is ASCII

bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

long long laterOf(const Entry& e) {
    wchar_t buf[32];
    GetPrivateProfileStringW(wide(e.name).c_str(), L"later", L"0", buf, 32, (std::wstring(e.dir) + settings::kFile).c_str());
    return _wtoi64(buf);
}

void setLater(const Entry& e, long long when) {
    WritePrivateProfileStringW(wide(e.name).c_str(), L"later", std::to_wstring(when).c_str(), (std::wstring(e.dir) + settings::kFile).c_str());
}

bool localeName(const std::string& s) {
    if (s.empty() || s.size() > 16) return false;
    for (char c : s) if (!(isalnum((unsigned char)c) || c == '-')) return false;
    return true;
}

// "notes" is a text for everyone, or an object with one text per locale. Anything over the limits is left out.
Notes readNotes(const Json& j) {
    Notes out;
    if (j.kind == Json::Str) { if (j.str.size() <= 600) out.push_back({"", j.str}); }
    else if (j.kind == Json::Obj)
        for (const auto& m : j.obj)
            if (out.size() < 16 && localeName(m.first) && m.second.kind == Json::Str && m.second.str.size() <= 600) out.push_back({m.first, m.second.str});
    return out;
}

// The latest release's signed manifest for one mod. Returns whether it holds a newer version, with everything checked.
bool fetch(const Entry& e, Pending& out) {
    std::string repo = e.repo;
    if (!safeRepo(repo)) { log("update: %s has no usable repository", e.name); return false; }
    std::wstring base = L"https://github.com/" + wide(repo) + L"/releases/latest/download/update.json";
    std::vector<uint8_t> manifest, sig;
    if (!httpGet(base, kMaxManifest, manifest) || !httpGet(base + L".sig", 64, sig) || sig.size() != 64) {
        log("update: %s: no manifest in the latest release (or no network)", e.name);
        return false;
    }
    if (!verifySignature(e.key, manifest.data(), manifest.size(), sig.data())) { log("update: %s: the manifest's signature is not valid, ignored", e.name); return false; }
    Json doc;
    if (!parseJson(std::string(manifest.begin(), manifest.end()), doc)) { log("update: %s: the manifest is not valid JSON", e.name); return false; }
    const Json *name = doc.get("name"), *version = doc.get("version"), *tag = doc.get("tag"), *files = doc.get("files");
    if (!name || !version || !tag || !files || name->kind != Json::Str || version->kind != Json::Str || tag->kind != Json::Str || files->kind != Json::Arr ||
        name->str != e.name || tag->str != "v" + version->str || files->arr.empty() || files->arr.size() > 8 || !validVersion(version->str)) {
        log("update: %s: the manifest is not for this mod or is malformed", e.name);
        return false;
    }
    if (!isNewer(version->str, e.version)) return false;
    Pending p{e, version->str, tag->str, {}, {}};
    if (const Json* notes = doc.get("notes")) p.notes = readNotes(*notes);
    for (const Json& f : files->arr) {
        const Json *n = f.get("name"), *a = f.get("asset"), *h = f.get("sha256"), *z = f.get("size");
        if (!n || !a || !h || !z || n->kind != Json::Str || a->kind != Json::Str || h->kind != Json::Str || z->kind != Json::Num ||
            !safeFileName(n->str) || !safeFileName(a->str) || !lowerHex64(h->str) || z->num < 1 || z->num > kMaxFile) {
            log("update: %s: a file entry of the manifest is not valid", e.name);
            return false;
        }
        p.files.push_back({n->str, a->str, h->str, (size_t)z->num});
    }
    out = p;
    return true;
}

DWORD WINAPI checkThread(void*) {
    Sleep(kStartDelayMs);
#ifdef VP_UPDATE_FAKE   // a build for trying the screens in the game: two mods have an update, and installing takes a few seconds
    Pending a{}, b{};
    a.notes = {{"en", "Fixes the Exit row in submenus and follows the game's language.\nThe screens in this build are a test: nothing is downloaded."},
               {"pt", "Corrige a linha Sair nos submenus e acompanha o idioma do jogo.\nAs telas deste build são um teste: nada \u00e9 baixado."}};
    a.files = {{"VicePatch.dll", "", "", 361000}};
    b.files = {{"EZKerosene.asi", "", "", 120000}, {"ViceHook.dll", "", "", 900000}};
    strcpy_s(a.mod.name, "Vice Patch"); a.version = "9.9.9";
    strcpy_s(b.mod.name, "EZ Kerosene"); b.version = "9.9.9";
    strcpy_s(a.mod.version, "0.1.1-alpha"); strcpy_s(b.mod.version, "0.13.1-alpha");
    { std::lock_guard<std::mutex> guard(g_lock); g_pending = {a, b}; }
    g_state = State::Ready;
    g_checked = true;
    return 0;
#endif
    Entry mods[kMaxEntries];
    int n = listMods(mods, kMaxEntries);
    std::vector<Pending> found;
    for (int i = 0; i < n; i++) {
        if (exists(std::wstring(mods[i].dir) + kOffSwitch)) { log("update: %s: checks are off (%ls is in the folder)", mods[i].name, kOffSwitch); continue; }
        if (laterOf(mods[i]) > (long long)time(nullptr)) continue;
        Pending p;
        if (fetch(mods[i], p)) { log("update: %s %s is out (this is %s)", p.mod.name, p.version.c_str(), p.mod.version); found.push_back(p); }
    }
    { std::lock_guard<std::mutex> guard(g_lock); g_pending = found; }
    g_state = found.empty() ? State::Idle : State::Ready;
    g_checked = true;
    return 0;
}

// Downloads, checks and puts in place the files of one mod.
bool install(const Pending& p) {
#ifdef VP_UPDATE_FAKE
    for (int i = 1; i <= 50; i++) { g_doneBytes = g_totalBytes * i / 50; Sleep(100); }
    return strcmp(p.mod.name, "EZ Kerosene") != 0;   // one succeeds and one fails, so both paths are lived through
#endif
    std::string repo = p.mod.repo;
    std::vector<NewFile> files;
    g_doneBytes = 0;
    for (const FileInfo& f : p.files) {
        std::vector<uint8_t> data;
        std::wstring url = L"https://github.com/" + wide(repo) + L"/releases/download/" + wide(p.tag) + L"/" + wide(f.asset);
        std::string hex;
        g_got = 0;
        if (!httpGet(url, f.size, data, &g_got) || data.size() != f.size || !sha256Hex(data.data(), data.size(), hex) || hex != f.sha256) {
            log("update: %s: %s did not download or did not match the manifest", p.mod.name, f.asset.c_str());
            return false;
        }
        files.push_back({wide(f.name), std::move(data)});
        g_doneBytes += f.size;
        g_got = 0;
    }
    std::string error;
    if (!replaceFiles(p.mod.dir, files, error)) { log("update: %s: %s, nothing was changed", p.mod.name, error.c_str()); return false; }
    log("update: %s is now %s on disk; the game has to be restarted to use it", p.mod.name, p.version.c_str());
    return true;
}

DWORD WINAPI installThread(void*) {
    std::vector<Pending> todo;
    { std::lock_guard<std::mutex> guard(g_lock); todo = g_pending; g_outcomes.clear(); }
    for (const Pending& p : todo) {
        size_t total = 0;
        for (const FileInfo& f : p.files) total += f.size;
        g_totalBytes = total ? total : 1;
        g_doneBytes = 0;
        g_got = 0;
        bool ok = install(p);
        std::lock_guard<std::mutex> guard(g_lock);
        g_outcomes.push_back({p.mod.name, ok});
    }
    g_state = State::Finished;
    return 0;
}

void run(LPTHREAD_START_ROUTINE fn, State during) {
    g_state = during;
    HANDLE t = CreateThread(nullptr, 0, fn, nullptr, 0, nullptr);
    if (t) CloseHandle(t); else g_state = State::Idle;
}
}  // namespace

void start(const Mod& mod) {
    removeLeftovers(mod.dir, mod.files);
    Entry e{};
    strncpy_s(e.name, mod.name, _TRUNCATE);
    strncpy_s(e.repo, mod.repo, _TRUNCATE);
    strncpy_s(e.version, mod.version, _TRUNCATE);
    wcsncpy_s(e.dir, mod.dir.c_str(), _TRUNCATE);
    memcpy(e.key, mod.key, 64);
    int role = registerMod(e);
    log("update: %s %s registered, %s", mod.name, mod.version, role == 1 ? "this one checks for updates" : role == 0 ? "another mod checks for updates" : "no shared block, no updates");
    if (role == 1) { g_leader = true; run(checkThread, State::Checking); }
}

bool isLeader() { return g_leader; }
bool checked() { return !g_leader || g_checked; }
State state() { return g_state; }

std::vector<Offer> offers() {
    std::vector<Offer> out;
    std::lock_guard<std::mutex> guard(g_lock);
    for (const Pending& p : g_pending) {
        size_t bytes = 0;
        for (const FileInfo& f : p.files) bytes += f.size;
        out.push_back({p.mod.name, p.mod.version, p.version, p.notes, (int)p.files.size(), bytes});
    }
    return out;
}

double progress() { double p = (double)(g_doneBytes + g_got) / (double)g_totalBytes; return p < 0 ? 0 : p > 1 ? 1 : p; }

std::vector<Outcome> outcomes() { std::lock_guard<std::mutex> guard(g_lock); return g_outcomes; }

void accept() { if (g_state == State::Ready) run(installThread, State::Installing); }

void later() {
    long long when = (long long)time(nullptr) + kLaterSeconds;
    { std::lock_guard<std::mutex> guard(g_lock); for (const Pending& p : g_pending) setLater(p.mod, when); }
    g_state = State::Idle;
}
}  // namespace vp::update
