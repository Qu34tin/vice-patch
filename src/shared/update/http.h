// An HTTPS GET with Windows' WinHTTP. Only https, redirects followed (never down to http), short timeouts, a size cap.
#pragma once
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace vp::update {
bool httpGet(const std::wstring& url, size_t maxBytes, std::vector<uint8_t>& out, std::atomic<size_t>* progress = nullptr);   // true only for a 200 answer within the cap; progress, if given, holds the bytes received so far
}
