// SHA-256 and ECDSA P-256 signatures, with Windows' own crypto (bcrypt), so there is no library to carry.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace vp::update {
bool sha256Hex(const uint8_t* data, size_t size, std::string& hex);   // lower case
// `key` is the public key as X then Y, 32 bytes each; `sig` is r then s, 32 bytes each, over the SHA-256 of the data.
bool verifySignature(const uint8_t key[64], const uint8_t* data, size_t size, const uint8_t sig[64]);
}
