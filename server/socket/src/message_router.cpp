// Message Router Implementation
#include "message_router.h"
#include "websocket.h"
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

// Simple JSON parser helpers (minimal implementation)
static std::string json_get_string(const std::string& json, const std::string& key) {
    size_t key_pos = json.find("\"" + key + "\"");
    if (key_pos == std::string::npos) return "";
    
    size_t colon = json.find(":", key_pos);
    size_t quote_start = json.find("\"", colon);
    size_t quote_end = json.find("\"", quote_start + 1);
    
    if (quote_start == std::string::npos || quote_end == std::string::npos) {
        return "";
    }
    
    return json.substr(quote_start + 1, quote_end - quote_start - 1);
}

MessageRouter::MessageRouter(std::shared_ptr<ClientRegistry> registry)
    : registry_(registry) {}

std::string MessageRouter::route_message(int sender_fd, const std::string& message_json) {
    // Parse command from JSON
    std::string command = json_get_string(message_json, "command");
    
    if (command == "register") {
        std::string client_id = json_get_string(message_json, "client_id");
        std::string display_name = json_get_string(message_json, "display_name");
        return handle_registration(sender_fd, client_id, display_name);
    } 
    else if (command == "broadcast") {
        std::string content = json_get_string(message_json, "message");
        return handle_broadcast(sender_fd, content);
    }
    else if (command == "direct_message") {
        std::string target_id = json_get_string(message_json, "target_id");
        std::string content = json_get_string(message_json, "message");
        return handle_direct_message(sender_fd, target_id, content);
    }
    else if (command == "help") {
        return handle_help();
    }
    
    // Unknown command
    std::ostringstream response;
    response << "{\"status\":\"error\",\"error\":\"Unknown command: " << command << "\"}";
    return response.str();
}

std::string MessageRouter::handle_registration(int socket_fd, const std::string& client_id,
                                              const std::string& display_name) {
    if (client_id.empty()) {
        return "{\"status\":\"error\",\"error\":\"client_id required\"}";
    }
    
    bool success = registry_->register_client(socket_fd, client_id, display_name);
    
    if (success) {
        std::ostringstream response;
        response << "{\"status\":\"ok\",\"command\":\"register\","
                << "\"client_id\":\"" << client_id << "\","
                << "\"message\":\"Registration successful\"}";
        return response.str();
    } else {
        return "{\"status\":\"error\",\"error\":\"Client ID already registered\"}";
    }
}

std::string MessageRouter::handle_broadcast(int sender_fd, const std::string& content) {
    auto sender = registry_->get_client(sender_fd);
    if (!sender || !sender->registered) {
        return "{\"status\":\"error\",\"error\":\"Not registered\"}";
    }
    
    // Create broadcast message
    std::ostringstream broadcast_msg;
    broadcast_msg << "{\"type\":\"broadcast\","
                 << "\"from\":\"" << sender->client_id << "\","
                 << "\"message\":\"" << content << "\"}";
    
    std::string msg_str = broadcast_msg.str();
    int sent_count = 0;
    
    // Send to all registered clients
    auto clients = registry_->get_all_clients();
    for (const auto& client : clients) {
        if (send_to_client(client->socket_fd, msg_str)) {
            ++sent_count;
        }
    }
    
    // Send acknowledgement to sender
    std::ostringstream ack;
    ack << "{\"status\":\"ok\",\"command\":\"broadcast\","
        << "\"recipients\":" << sent_count << "}";
    return ack.str();
}

std::string MessageRouter::handle_direct_message(int sender_fd, const std::string& target_id,
                                                const std::string& content) {
    auto sender = registry_->get_client(sender_fd);
    if (!sender || !sender->registered) {
        return "{\"status\":\"error\",\"error\":\"Not registered\"}";
    }
    
    auto target = registry_->get_client_by_id(target_id);
    if (!target) {
        return "{\"status\":\"error\",\"error\":\"Target client not found\"}";
    }
    
    // Create direct message
    std::ostringstream dm;
    dm << "{\"type\":\"direct_message\","
       << "\"from\":\"" << sender->client_id << "\","
       << "\"message\":\"" << content << "\"}";
    
    if (send_to_client(target->socket_fd, dm.str())) {
        return "{\"status\":\"ok\",\"command\":\"direct_message\"}";
    } else {
        return "{\"status\":\"error\",\"error\":\"Failed to send message\"}";
    }
}

std::string MessageRouter::handle_help() {
    return "{\"status\":\"ok\",\"commands\":["
           "\"register\",\"broadcast\",\"direct_message\",\"help\""
           "]}";
}

bool MessageRouter::send_to_client(int socket_fd, const std::string& message) {
    auto frame = websocket::create_frame(websocket::Opcode::TEXT, message);
    ssize_t sent = send(socket_fd, frame.data(), frame.size(), 0);
    return sent == static_cast<ssize_t>(frame.size());
}
