// WebSocket Protocol Handler
// Implements basic WebSocket frame parsing and handshake
#ifndef WEBSOCKET_H
#define WEBSOCKET_H

#include <string>
#include <vector>
#include <cstdint>

namespace websocket {

// WebSocket frame opcodes
enum class Opcode : uint8_t {
    CONTINUATION = 0x0,
    TEXT = 0x1,
    BINARY = 0x2,
    CLOSE = 0x8,
    PING = 0x9,
    PONG = 0xA
};

// WebSocket frame structure
struct Frame {
    bool fin;
    Opcode opcode;
    bool masked;
    uint64_t payload_length;
    uint8_t mask[4];
    std::vector<uint8_t> payload;
};

// Parse HTTP upgrade request and generate WebSocket handshake response
std::string handle_handshake(const std::string& request);

// Parse WebSocket frame from raw bytes
Frame parse_frame(const std::vector<uint8_t>& data, size_t& bytes_consumed);

// Create WebSocket frame for sending
std::vector<uint8_t> create_frame(Opcode opcode, const std::string& payload);

// Decode masked payload
void unmask_payload(std::vector<uint8_t>& payload, const uint8_t mask[4]);

} // namespace websocket

#endif // WEBSOCKET_H
