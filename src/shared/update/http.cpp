#include "http.h"
#include <windows.h>
#include <winhttp.h>

namespace vp::update {
namespace {
constexpr ULONGLONG kTotalMs = 60000;   // however slowly the bytes come, a download ends by then
struct Handle {
    HINTERNET h;
    ~Handle() { if (h) WinHttpCloseHandle(h); }
};
}  // namespace

bool httpGet(const std::wstring& url, size_t maxBytes, std::vector<uint8_t>& out, std::atomic<size_t>* progress) {
    out.clear();
    ULONGLONG began = GetTickCount64();
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof uc;
    wchar_t host[256], path[2048];
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc) || uc.nScheme != INTERNET_SCHEME_HTTPS) return false;

    Handle session{WinHttpOpen(L"ModUpdater/1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)};
    if (!session.h) return false;
    WinHttpSetTimeouts(session.h, 10000, 10000, 15000, 30000);
    Handle conn{WinHttpConnect(session.h, host, uc.nPort, 0)};
    if (!conn.h) return false;
    Handle req{WinHttpOpenRequest(conn.h, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)};
    if (!req.h) return false;
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(req.h, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy);
    if (!WinHttpSendRequest(req.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) || !WinHttpReceiveResponse(req.h, nullptr)) return false;
    DWORD status = 0, size = sizeof status;
    if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) || status != 200) return false;
    for (;;) {
        DWORD got = 0;
        if (!WinHttpQueryDataAvailable(req.h, &got)) return false;
        if (!got) return true;
        if (GetTickCount64() - began > kTotalMs) { out.clear(); return false; }
        if (out.size() + got > maxBytes) { out.clear(); return false; }
        size_t at = out.size();
        out.resize(at + got);
        DWORD read = 0;
        if (!WinHttpReadData(req.h, out.data() + at, got, &read)) { out.clear(); return false; }
        out.resize(at + read);
        if (progress) *progress = out.size();
    }
}
}  // namespace vp::update
