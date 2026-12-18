#include "crypto.h"
#include <windows.h>
#include <bcrypt.h>
#include <vector>

namespace vp::update {
namespace {
bool sha256(const uint8_t* data, size_t size, uint8_t out[32]) {
    return BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, const_cast<PUCHAR>(data), (ULONG)size, out, 32) == 0 && size <= 0xFFFFFFFFu;
}
}  // namespace

bool sha256Hex(const uint8_t* data, size_t size, std::string& hex) {
    uint8_t h[32];
    if (!sha256(data, size, h)) return false;
    static const char digits[] = "0123456789abcdef";
    hex.clear();
    for (uint8_t b : h) { hex += digits[b >> 4]; hex += digits[b & 15]; }
    return true;
}

bool verifySignature(const uint8_t key[64], const uint8_t* data, size_t size, const uint8_t sig[64]) {
    uint8_t digest[32];
    if (!sha256(data, size, digest)) return false;
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) != 0) return false;
    std::vector<uint8_t> blob(sizeof(BCRYPT_ECCKEY_BLOB) + 64);
    auto* head = reinterpret_cast<BCRYPT_ECCKEY_BLOB*>(blob.data());
    head->dwMagic = BCRYPT_ECDSA_PUBLIC_P256_MAGIC;
    head->cbKey = 32;
    memcpy(blob.data() + sizeof *head, key, 64);
    BCRYPT_KEY_HANDLE k = nullptr;
    bool ok = BCryptImportKeyPair(alg, nullptr, BCRYPT_ECCPUBLIC_BLOB, &k, blob.data(), (ULONG)blob.size(), 0) == 0 &&
              BCryptVerifySignature(k, nullptr, digest, 32, const_cast<PUCHAR>(sig), 64, 0) == 0;
    if (k) BCryptDestroyKey(k);
    BCryptCloseAlgorithmProvider(alg, 0);
    return ok;
}
}  // namespace vp::update
