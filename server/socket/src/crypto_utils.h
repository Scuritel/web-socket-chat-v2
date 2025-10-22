// Simple crypto utilities for WebSocket (no OpenSSL dependency)
#ifndef CRYPTO_UTILS_H
#define CRYPTO_UTILS_H

#include <string>
#include <cstdint>

namespace crypto {

// SHA-1 hash
void sha1(const uint8_t* data, size_t len, uint8_t hash[20]);

// Base64 encode
std::string base64_encode(const uint8_t* data, size_t len);

} // namespace crypto

#endif // CRYPTO_UTILS_H
