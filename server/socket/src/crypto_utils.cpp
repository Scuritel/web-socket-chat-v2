// Simple SHA-1 and Base64 implementation (no external dependencies)
#include "crypto_utils.h"
#include <cstring>
#include <sstream>
#include <iomanip>

namespace crypto {

// SHA-1 implementation
static uint32_t rol(uint32_t value, unsigned int bits) {
    return (value << bits) | (value >> (32 - bits));
}

void sha1(const uint8_t* data, size_t len, uint8_t hash[20]) {
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;
    
    // Prepare message with padding
    size_t ml = len * 8;
    size_t padded_len = ((len + 8) / 64 + 1) * 64;
    uint8_t* padded = new uint8_t[padded_len]();
    
    std::memcpy(padded, data, len);
    padded[len] = 0x80;
    
    // Append length as big-endian 64-bit
    for (int i = 0; i < 8; ++i) {
        padded[padded_len - 1 - i] = (ml >> (i * 8)) & 0xFF;
    }
    
    // Process blocks
    for (size_t i = 0; i < padded_len; i += 64) {
        uint32_t w[80];
        
        // Prepare message schedule
        for (int t = 0; t < 16; ++t) {
            w[t] = (padded[i + t*4] << 24) |
                   (padded[i + t*4 + 1] << 16) |
                   (padded[i + t*4 + 2] << 8) |
                   (padded[i + t*4 + 3]);
        }
        
        for (int t = 16; t < 80; ++t) {
            w[t] = rol(w[t-3] ^ w[t-8] ^ w[t-14] ^ w[t-16], 1);
        }
        
        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        
        for (int t = 0; t < 80; ++t) {
            uint32_t f, k;
            if (t < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (t < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (t < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }
            
            uint32_t temp = rol(a, 5) + f + e + k + w[t];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = temp;
        }
        
        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }
    
    delete[] padded;
    
    // Output hash
    hash[0]  = (h0 >> 24) & 0xFF;
    hash[1]  = (h0 >> 16) & 0xFF;
    hash[2]  = (h0 >> 8) & 0xFF;
    hash[3]  = h0 & 0xFF;
    hash[4]  = (h1 >> 24) & 0xFF;
    hash[5]  = (h1 >> 16) & 0xFF;
    hash[6]  = (h1 >> 8) & 0xFF;
    hash[7]  = h1 & 0xFF;
    hash[8]  = (h2 >> 24) & 0xFF;
    hash[9]  = (h2 >> 16) & 0xFF;
    hash[10] = (h2 >> 8) & 0xFF;
    hash[11] = h2 & 0xFF;
    hash[12] = (h3 >> 24) & 0xFF;
    hash[13] = (h3 >> 16) & 0xFF;
    hash[14] = (h3 >> 8) & 0xFF;
    hash[15] = h3 & 0xFF;
    hash[16] = (h4 >> 24) & 0xFF;
    hash[17] = (h4 >> 16) & 0xFF;
    hash[18] = (h4 >> 8) & 0xFF;
    hash[19] = h4 & 0xFF;
}

// Base64 encoding
std::string base64_encode(const uint8_t* data, size_t len) {
    static const char table[] = 
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    std::string result;
    result.reserve(((len + 2) / 3) * 4);
    
    for (size_t i = 0; i < len; i += 3) {
        uint32_t n = data[i] << 16;
        if (i + 1 < len) n |= data[i + 1] << 8;
        if (i + 2 < len) n |= data[i + 2];
        
        result += table[(n >> 18) & 0x3F];
        result += table[(n >> 12) & 0x3F];
        result += (i + 1 < len) ? table[(n >> 6) & 0x3F] : '=';
        result += (i + 2 < len) ? table[n & 0x3F] : '=';
    }
    
    return result;
}

} // namespace crypto
