// WebSocket Protocol Implementation
#include "websocket.h"
#include "crypto_utils.h"
#include <sstream>
#include <iomanip>
#include <cstring>

namespace websocket {

// WebSocket GUID for handshake
static const char* WS_GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

std::string handle_handshake(const std::string& request) {
    // Extract Sec-WebSocket-Key from request
    size_t key_pos = request.find("Sec-WebSocket-Key:");
    if (key_pos == std::string::npos) {
        return "";
    }
    
    size_t key_start = request.find_first_not_of(" ", key_pos + 18);
    size_t key_end = request.find("\r\n", key_start);
    std::string client_key = request.substr(key_start, key_end - key_start);
    
    // Compute accept key: SHA1(client_key + GUID) then base64
    std::string combined = client_key + WS_GUID;
    uint8_t hash[20];
    crypto::sha1(reinterpret_cast<const uint8_t*>(combined.c_str()), 
                 combined.length(), hash);
    
    std::string accept_key = crypto::base64_encode(hash, 20);
    
    // Build response
    std::ostringstream response;
    response << "HTTP/1.1 101 Switching Protocols\r\n"
             << "Upgrade: websocket\r\n"
             << "Connection: Upgrade\r\n"
             << "Sec-WebSocket-Accept: " << accept_key << "\r\n"
             << "\r\n";
    
    return response.str();
}

Frame parse_frame(const std::vector<uint8_t>& data, size_t& bytes_consumed) {
    Frame frame;
    bytes_consumed = 0;
    
    if (data.size() < 2) {
        return frame; // Not enough data
    }
    
    // Parse first byte
    frame.fin = (data[0] & 0x80) != 0;
    frame.opcode = static_cast<Opcode>(data[0] & 0x0F);
    
    // Parse second byte
    frame.masked = (data[1] & 0x80) != 0;
    uint64_t payload_len = data[1] & 0x7F;
    
    size_t offset = 2;
    
    // Extended payload length
    if (payload_len == 126) {
        if (data.size() < offset + 2) return frame;
        payload_len = (static_cast<uint64_t>(data[offset]) << 8) |
                      static_cast<uint64_t>(data[offset + 1]);
        offset += 2;
    } else if (payload_len == 127) {
        if (data.size() < offset + 8) return frame;
        payload_len = 0;
        for (int i = 0; i < 8; ++i) {
            payload_len = (payload_len << 8) | static_cast<uint64_t>(data[offset + i]);
        }
        offset += 8;
    }
    
    frame.payload_length = payload_len;
    
    // Masking key
    if (frame.masked) {
        if (data.size() < offset + 4) return frame;
        std::memcpy(frame.mask, &data[offset], 4);
        offset += 4;
    }
    
    // Payload
    if (data.size() < offset + payload_len) return frame;
    
    frame.payload.assign(data.begin() + offset, 
                        data.begin() + offset + payload_len);
    
    if (frame.masked) {
        unmask_payload(frame.payload, frame.mask);
    }
    
    bytes_consumed = offset + payload_len;
    return frame;
}

std::vector<uint8_t> create_frame(Opcode opcode, const std::string& payload) {
    std::vector<uint8_t> frame;
    
    // First byte: FIN=1, opcode
    frame.push_back(0x80 | static_cast<uint8_t>(opcode));
    
    // Payload length (server doesn't mask)
    size_t payload_len = payload.length();
    if (payload_len < 126) {
        frame.push_back(static_cast<uint8_t>(payload_len));
    } else if (payload_len < 65536) {
        frame.push_back(126);
        frame.push_back((payload_len >> 8) & 0xFF);
        frame.push_back(payload_len & 0xFF);
    } else {
        frame.push_back(127);
        for (int i = 7; i >= 0; --i) {
            frame.push_back((payload_len >> (i * 8)) & 0xFF);
        }
    }
    
    // Payload
    frame.insert(frame.end(), payload.begin(), payload.end());
    
    return frame;
}

void unmask_payload(std::vector<uint8_t>& payload, const uint8_t mask[4]) {
    for (size_t i = 0; i < payload.size(); ++i) {
        payload[i] ^= mask[i % 4];
    }
}

} // namespace websocket
