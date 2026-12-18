// Checks the updater's parts that do not need the game: versions, JSON, hashes and signatures, swapping files while one is loaded,
// and how mods in one process elect a leader. Run test.bat.
#include <windows.h>
#include <bcrypt.h>
#include <cstdio>
#include <string>
#include <vector>
#include "shared/log.h"
#include "shared/update/crypto.h"
#include "shared/update/files.h"
#include "shared/update/json.h"
#include "shared/update/registry.h"
#include "shared/update/notes.h"
#include "shared/update/version.h"

namespace vp { void log(const char*, ...) {} }   // the updater logs through the DLL's log; here there is none

using namespace vp::update;
static int g_failed;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); g_failed++; } } while (0)

static void versions() {
    CHECK(isNewer("0.1.1-alpha", "0.1.0-alpha"));
    CHECK(isNewer("0.2.0", "0.1.9"));
    CHECK(isNewer("0.1.0", "0.1.0-alpha"));        // a release outranks its prerelease
    CHECK(!isNewer("0.1.0-alpha", "0.1.0"));
    CHECK(isNewer("0.1.0-alpha.2", "0.1.0-alpha.1"));
    CHECK(isNewer("0.1.0-alpha.10", "0.1.0-alpha.9"));
    CHECK(isNewer("0.1.0-beta", "0.1.0-alpha"));
    CHECK(!isNewer("0.1.0", "0.1.0"));             // not older, not equal
    CHECK(!isNewer("0.1.0", "0.1.1"));             // never a downgrade
    CHECK(isNewer("v1.0.0", "0.9.9"));
    CHECK(!isNewer("1.0", "0.9.9"));               // not a version
    CHECK(!isNewer("", "0.9.9"));
    CHECK(!isNewer("1.0.0-", "0.9.9"));
}

static void json() {
    Json j;
    const std::string doc = R"({"name":"Vice Patch","n":[1,2,{"a":true}],"f":1.5,"s":"a\"b\u0041"})";   // outside CHECK: its stringizing would read the \u as an escape
    CHECK(parseJson(doc, j));
    CHECK(j.get("name") && j.get("name")->str == "Vice Patch");
    CHECK(j.get("n") && j.get("n")->arr.size() == 3 && j.get("n")->arr[2].get("a")->b);
    CHECK(j.get("s")->str == "a\"bA");
    Json bad;
    CHECK(!parseJson("{\"a\":1", bad));
    CHECK(!parseJson("{\"a\":1} x", bad));
    CHECK(!parseJson("[1,]", bad));
    CHECK(!parseJson(std::string(100, '['), bad));   // too deep
    CHECK(!parseJson(std::string(70 * 1024, ' '), bad));   // too big
}

static bool signWith(BCRYPT_KEY_HANDLE key, const std::string& data, uint8_t sig[64]) {
    uint8_t digest[32];
    ULONG got = 0;
    return BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, (PUCHAR)data.data(), (ULONG)data.size(), digest, 32) == 0 &&
           BCryptSignHash(key, nullptr, digest, 32, sig, 64, &got, 0) == 0 && got == 64;
}

static void crypto() {
    std::string hex;
    CHECK(sha256Hex((const uint8_t*)"abc", 3, hex) && hex == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    BCRYPT_ALG_HANDLE alg;
    BCRYPT_KEY_HANDLE key;
    CHECK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) == 0);
    CHECK(BCryptGenerateKeyPair(alg, &key, 256, 0) == 0 && BCryptFinalizeKeyPair(key, 0) == 0);
    ULONG n = 0;
    std::vector<uint8_t> blob(256);
    CHECK(BCryptExportKey(key, nullptr, BCRYPT_ECCPUBLIC_BLOB, blob.data(), (ULONG)blob.size(), &n, 0) == 0 && n == sizeof(BCRYPT_ECCKEY_BLOB) + 64);
    uint8_t pub[64];
    memcpy(pub, blob.data() + sizeof(BCRYPT_ECCKEY_BLOB), 64);

    std::string manifest = R"({"name":"Vice Patch","version":"0.2.0"})";
    uint8_t sig[64];
    CHECK(signWith(key, manifest, sig));
    CHECK(verifySignature(pub, (const uint8_t*)manifest.data(), manifest.size(), sig));
    std::string other = manifest + " ";
    CHECK(!verifySignature(pub, (const uint8_t*)other.data(), other.size(), sig));   // changed data
    sig[10] ^= 1;
    CHECK(!verifySignature(pub, (const uint8_t*)manifest.data(), manifest.size(), sig));   // changed signature
    sig[10] ^= 1;
    pub[5] ^= 1;
    CHECK(!verifySignature(pub, (const uint8_t*)manifest.data(), manifest.size(), sig));   // someone else's key
    BCryptDestroyKey(key);
    BCryptCloseAlgorithmProvider(alg, 0);
}

static std::wstring tempDir() {   // under build\test, where test.bat runs from
    wchar_t cwd[MAX_PATH];
    GetCurrentDirectoryW(MAX_PATH, cwd);
    std::wstring d = std::wstring(cwd) + L"\\build\\test\\work-" + std::to_wstring(GetCurrentProcessId()) + L"\\";
    CreateDirectoryW(d.c_str(), nullptr);
    return d;
}
static std::string readAll(const std::wstring& p) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return "<missing>";
    char buf[64]; DWORD got = 0; ReadFile(f, buf, sizeof buf, &got, nullptr); CloseHandle(f);
    return std::string(buf, got);
}
static void put(const std::wstring& p, const char* s) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    DWORD w; WriteFile(f, s, (DWORD)strlen(s), &w, nullptr); CloseHandle(f);
}
static NewFile nf(const wchar_t* name, const char* text) { return {name, std::vector<uint8_t>(text, text + strlen(text))}; }

static void files() {
    CHECK(safeFileName("VicePatch.dll"));
    CHECK(!safeFileName("..\\x.dll") && !safeFileName("a/b") && !safeFileName("") && !safeFileName("x.old") && !safeFileName("x.new") && !safeFileName(".hidden"));

    std::wstring d = tempDir();
    std::string error;
    put(d + L"a.txt", "old a");
    put(d + L"b.txt", "old b");
    CHECK(replaceFiles(d, {nf(L"a.txt", "new a"), nf(L"b.txt", "new b"), nf(L"c.txt", "new c")}, error));
    CHECK(readAll(d + L"a.txt") == "new a" && readAll(d + L"b.txt") == "new b" && readAll(d + L"c.txt") == "new c");
    CHECK(readAll(d + L"a.txt.old") == "old a");
    const wchar_t* names[] = {L"a.txt", L"b.txt", nullptr};
    removeLeftovers(d, names);
    CHECK(readAll(d + L"a.txt.old") == "<missing>");

    // A failure part-way undoes everything: b.txt is held open without sharing, so it cannot be renamed.
    put(d + L"a.txt", "old a");
    put(d + L"b.txt", "old b");
    HANDLE hold = CreateFileW((d + L"b.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(!replaceFiles(d, {nf(L"a.txt", "new a"), nf(L"b.txt", "new b")}, error));
    CloseHandle(hold);
    CHECK(readAll(d + L"a.txt") == "old a" && readAll(d + L"b.txt") == "old b");
    CHECK(readAll(d + L"a.txt.new") == "<missing>" && readAll(d + L"b.txt.new") == "<missing>");

    // The case that matters: the file is a DLL loaded in this process.
    std::wstring dll = d + L"mod.dll";
    CopyFileW(L"C:\\Windows\\System32\\version.dll", dll.c_str(), FALSE);
    HMODULE m = LoadLibraryW(dll.c_str());
    CHECK(m != nullptr);
    CHECK(replaceFiles(d, {nf(L"mod.dll", "replacement")}, error));
    CHECK(readAll(dll) == "replacement");
    CHECK(GetModuleHandleW(dll.c_str()) == m);   // the old one keeps running
    FreeLibrary(m);
    const wchar_t* dlls[] = {L"mod.dll", nullptr};
    removeLeftovers(d, dlls);
    CHECK(readAll(dll + L".old") == "<missing>");

    for (const wchar_t* f : {L"a.txt", L"b.txt", L"c.txt", L"mod.dll"}) DeleteFileW((d + f).c_str());
    RemoveDirectoryW(d.c_str());
}

static Entry mod(const char* name) { Entry e{}; strcpy_s(e.name, name); strcpy_s(e.repo, "o/r"); strcpy_s(e.version, "1.0.0"); return e; }

static DWORD WINAPI otherMod(void* r) { *(int*)r = registerMod(mod("second")); return 0; }

static void registry() {
    CHECK(registerMod(mod("first")) == 1);   // the first to register leads
    int second = -2;
    HANDLE t = CreateThread(nullptr, 0, otherMod, &second, 0, nullptr);
    WaitForSingleObject(t, 5000);
    CloseHandle(t);
    CHECK(second == 0);
    CHECK(registerMod(mod("third")) == 0);
    Entry all[kMaxEntries];
    CHECK(listMods(all, kMaxEntries) == 3 && !strcmp(all[0].name, "first") && !strcmp(all[2].name, "third"));
}

void notes() {
    Notes n = {{"en", "english"}, {"pt-BR", "brasil"}, {"pt-PT", "portugal"}, {"fr", "francais"}};
    CHECK(pickNote(n, "pt-BR") == "brasil");
    CHECK(pickNote(n, "PT-pt") == "portugal");   // the case does not matter
    CHECK(pickNote(n, "fr-FR") == "francais");   // the same language, another region
    CHECK(pickNote(n, "ru-RU") == "english");    // none for the language: English
    CHECK(pickNote({{"", "all"}}, "ja-JP") == "all");
    CHECK(pickNote({{"de", "deutsch"}}, "ja-JP") == "deutsch");   // no English either: the first
    CHECK(pickNote({}, "en-US").empty());
}

int main() {
    versions();
    json();
    crypto();
    files();
    registry();
    notes();
    printf(g_failed ? "%d check(s) failed\n" : "all checks passed\n", g_failed);
    return g_failed ? 1 : 0;
}
